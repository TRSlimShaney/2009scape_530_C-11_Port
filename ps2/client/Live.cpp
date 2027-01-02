#include "Live.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "Clocks.h"
#include "client/Client.h"
#include "config/ConsoleProfile.h"
#include "graphics/ChipFiller.h"
#include "graphics/ChipPainter.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Textures.h"

using namespace rt4;
using clocks::Scope;

namespace {

const float BIAS_UNIT = 1.0f / 9e6f;  // of Rasteriser::depthBias, as ChipFiller has it
const int COLOR_PAGES = 3;            // for the colors of 24 textures, and the rest for their pixels
const size_t MOST_KEPT = 1400 << 10;  // bytes, before what isn't on the picture has to go at once
const uint32_t KEPT_FOR = 100;        // pictures that a model isn't on

uint32_t* dmaJump(uint32_t* tag, uint32_t to) {
    tag[0] = 2u << 28;
    tag[1] = to;
    tag[2] = tag[3] = 0;
    return tag + 4;
}

} // namespace

Live::Live(Client& client, ChipPainter& painter) : client_(client), painter_(painter), pieces_(chain::programs(), ps2::Target{chain::DEPTHS, {}}), nextPage_(chain::TEXTURES + COLOR_PAGES) {}

// ---- the picture ---------------------------------------------------------------------------

void Live::begin() {
    const Scope scope(clocks::CHAIN);
    painter_.flush();  // what comes before it
    const Rasteriser& rasteriser = client_.rasteriser;
    pieces_.lookAtPart(client_.raster.clipLeft, client_.raster.clipTop, rasteriser.width, rasteriser.height, rasteriser.centerX, rasteriser.centerY, reinterpret_cast<const uint32_t*>(rasteriser.palette.data()));
    ps2::Pieces::Choice choice;
    choice.picturePage = page;
    if (!pieces_.setUpChip(chain::room(), choice)) {
        split();
        pieces_.setUpChip(chain::room(), choice);
    }
    groundTexture_ = -1;
    isDrawn = true;
    lastScene_ = picture_;
    counts.scenes++;
}

void Live::end() {
    const Scope scope(clocks::CHAIN);
    drawLate();
#ifdef _EE
    if (!ConsoleProfile::hasSmoothEdges()) return;
    const Rasteriser& rasteriser = client_.rasteriser;
    const int left = std::max(client_.raster.clipLeft, 0), top = std::max(client_.raster.clipTop, 0), right = std::min(client_.raster.clipLeft + rasteriser.width, +chain::WIDTH), bottom = std::min(client_.raster.clipTop + rasteriser.height, +chain::HEIGHT);
    if (right - left > chain::WIDTH / 2 && bottom - top > chain::HEIGHT / 4) smooth_.send(page, left, top, right, bottom);  // the world, and no model in an interface
#endif
}

void Live::drawLate() {
    closeRun();
    linkLate();
    size_t done = 0;
    for (const LateRun& each : lateRuns_) {
        copy(each.run, &late_[done], each.corners);
        done += each.corners;
    }
    lateRuns_.clear();
    late_.clear();
}

void Live::pictureDone() {
    isDrawn = false;
    picture_++;
    if (picture_ - lastScene_ > 10) dropAll();  // another map is loaded
    else if (picture_ % 16 == 0 || counts.kept > MOST_KEPT) dropUnused(counts.kept > MOST_KEPT ? 1 : KEPT_FOR);
}

// The chain is full: what there is of the scene is drawn already, and the rest comes with the next one.
void Live::split() {
    linkLate();
    chain::send();
}

// ---- models --------------------------------------------------------------------------------

void Live::drop(Model& model) {
    if (model.memory != nullptr) chain::freeLater(model.memory);
    counts.kept -= model.bytes;
    model.memory = nullptr;
    model.bytes = 0;
}

void Live::dropUnused(uint32_t pictures) {
    for (auto each = models_.begin(); each != models_.end();) {
        Model& model = *each->second;
        if (model.shape && picture_ - model.shapeUsed > 50) model.shape.reset();
        if (picture_ - model.used <= pictures) {
            ++each;
            continue;
        }
        drop(model);
        each = models_.erase(each);
    }
}

void Live::dropAll() {
    for (const auto& each : models_) drop(*each.second);
    models_.clear();
    slots_.clear();
    nextPage_ = chain::TEXTURES + COLOR_PAGES;
}

void Live::forget() {
    dropAll();
    forOne_.shape.reset();
    for (int half = 0; half < 2; half++) chain::send();  // the memory is free when the chains that used it are drawn
}

bool Live::build(const SceneShape& shape, bool moves, ps2::Room& room, Model& to) {
    const ps2::Shape from = {shape.vertices.data(), (uint32_t)shape.vertices.size() / 3, shape.faces.data(), shape.uvs.data(), shape.groups.data(), (uint32_t)shape.groups.size(), {}, {}, 3};
    to.built = ps2::Built();
    to.groups = shape.groups;
    to.textures.clear();
    to.hasOpaque = to.hasSeeThrough = false;
    for (const scene::Group& group : shape.groups) {
        (group.isSeeThrough != 0 ? to.hasSeeThrough : to.hasOpaque) = true;
        if (group.texture >= 0) to.textures.push_back(group.texture);
    }
    return pieces_.buildShared(from, moves, room, to.built) && (moves || pieces_.buildSeeThrough(from, room, to.built.seeThrough));
}

// Into the chain itself, which passes it over
bool Live::buildInChain(const SceneShape& shape) {
    uint32_t* before = nullptr;
    if (!ps2::Pieces::jump(chain::room(), before)) return false;
    const bool isBuilt = build(shape, false, chain::room(), forOne_);
    ps2::Pieces::land(chain::room(), before);
    return isBuilt;
}

// Flames are seen through differently in each picture. To keep them all would only drive out the rest.
bool Live::flickers(const Identity& identity) const {
    if (identity.alpha == nullptr) return false;
    int others = 0;
    for (const auto& each : models_) others += each.first.triangles == identity.triangles && each.first.colors == identity.colors && each.first.alpha != identity.alpha;
    return others >= 4;
}

// Where its triangles are in memory; they are put there the first time. Null if there is no room.
Live::Model* Live::find(SoftwareModel& model, bool& moves) {
    Identity identity;
    const bool isKept = model.getIdentity(client_, identity);
    moves = isKept && identity.vertices == nullptr;
    if (isKept) {
        const auto known = models_.find(identity);
        if (known != models_.end()) {
            Model& found = *known->second;
            if (found.used != picture_) {
                found.used = picture_;
                for (const int texture : found.textures) useTexture(slots_[(size_t)texture]);
            }
            return &found;
        }
    }
    if (slots_.size() + 4 > COLOR_PAGES * 8 || nextPage_ + 8 > chain::PAGES) {  // no more textures: again from the start
        counts.emptied++;
        dropAll();
    }
    const Ref<SoftwareModel> kept = model.keptForIdentity();
    SceneShape shape(client_, *kept, *this);
    if (shape.faces.empty()) return nullptr;
    if (!isKept || !shape.isComplete || flickers(identity)) {
        counts.forOne++;
        moves = false;
        for (int tries = 0; tries < 2; tries++) {
            if (buildInChain(shape)) {
                forOne_.shape.reset(new SceneShape(shape));
                return &forOne_;
            }
            split();
        }
        counts.tooLarge++;
        return nullptr;
    }
    std::unique_ptr<Model> made(new Model());
    for (int tries = 0; tries < 2; tries++) {
        // Made where the chain goes on, and then copied to a place of its own
        ps2::Room& all = chain::room();
        ps2::Room room(all.next(), 0, all.left());
        if (!build(shape, moves, room, *made)) {
            split();
            continue;
        }
        made->bytes = room.used();
        if (made->bytes != 0) {
            made->memory = chain::take(made->bytes);
            if (made->memory == nullptr) return nullptr;
            std::memcpy(made->memory, all.next(), made->bytes);
            const uint32_t start = chain::addressOf(made->memory);
            for (ps2::Batch& batch : made->built.batches) batch.address += start;
            for (ps2::Batch& batch : made->built.seeThrough) batch.address += start;
        }
        made->from = model.keptForIdentity();  // not "kept", which has worked out its colors
        made->used = picture_;
        if (moves && made->hasSeeThrough) {  // as addModel() needs it
            made->shape.reset(new SceneShape(std::move(shape)));
            made->shapeUsed = picture_;
        }
        counts.made++;
        counts.kept += made->bytes;
        counts.mostKept = std::max(counts.mostKept, counts.kept);
        Model* const result = made.get();
        models_[identity] = std::move(made);
        return result;
    }
    counts.tooLarge++;
    return nullptr;
}

void Live::place(ps2::Shape shape, const Model& model, const scene::Placement& placement, ps2::Pieces::Reach reach, bool seeThrough) {
    for (int tries = 0; tries < 2; tries++) {
        ps2::Room& room = chain::room();
        uint32_t* before = nullptr;
        if (seeThrough && !ps2::Pieces::jump(room, before)) {
            split();
            continue;
        }
        const uint32_t start = room.addressOf(room.next());
        const bool isPlaced = pieces_.place(room, shape, model.built, placement, reach, seeThrough);
        if (seeThrough) {
            uint32_t* const last = room.next();  // leads to the next of its kind, which isn't known yet
            room.take(dmaJump(last, 0));
            ps2::Pieces::land(room, before);
            if (lateLast_ != nullptr) dmaJump(lateLast_, start);
            else lateFirst_ = start;
            lateLast_ = last;
        }
        if (isPlaced) return;
        split();  // what was done is done again, in the same place
        if (&model == &forOne_) {  // it was in the chain that is gone, whose memory is the one after this one's
            if (!buildInChain(*forOne_.shape)) break;
            shape.groups = forOne_.groups.data();
        }
    }
    counts.tooLarge++;
}

void Live::linkLate() {
    if (lateLast_ == nullptr) return;
    ps2::Room& room = chain::room();
    room.take(dmaJump(room.next(), lateFirst_));
    dmaJump(lateLast_, room.addressOf(room.next()));
    lateLast_ = nullptr;
}

void Live::addModel(SoftwareModel& model, const ModelView& view, float bias) {
    const Scope scope(clocks::CHAIN);
    if (model.triangleCount == 0) return;
    scene::Placement placement = {};
    view.toMatrix(placement.toCamera);
    placement.bias = bias * BIAS_UNIT;
    ps2::Shape shape = {};
    const Bounds& box = model.bounds();
    const int lowest[3] = {box.minX, box.minY, box.minZ}, highest[3] = {box.maxX, box.maxY, box.maxZ};
    std::copy(lowest, lowest + 3, shape.lowest);
    std::copy(highest, highest + 3, shape.highest);
    const ps2::Pieces::Reach reach = pieces_.reachOf(shape, placement);
    if (reach == ps2::Pieces::BESIDE) return;
    closeRun();
    bool moves;
    Model* const found = find(model, moves);
    if (found == nullptr) return;
    counts.models++;
    placement.moves = moves;
    shape.vertexCount = (uint32_t)model.vertexCount;
    shape.groups = found->groups.data();
    shape.groupCount = (uint32_t)found->groups.size();
    shape.step = moves ? 4 : 3;
    if (moves) {
        const uint64_t* vertices = model.packedToShow();
        if (vertices == nullptr) {
            if ((int)vertices_.size() < model.vertexCount) vertices_.resize((size_t)model.vertexCount);
            model.getVertices(vertices_.data());
            vertices = vertices_.data();
        }
        shape.vertices = reinterpret_cast<const int16_t*>(vertices);
    }
    if ((moves && found->hasSeeThrough) || reach == ps2::Pieces::TOO_FAR) {
        if (!found->shape) {
            const Ref<SoftwareModel> unpacked = makeRef<SoftwareModel>(*found->from);
            found->shape.reset(new SceneShape(client_, *unpacked, *this));
        }
        found->shapeUsed = picture_;
        if (moves && model.triangleAlpha) {  // may be seen through more or less than in the picture before
            SceneShape& own = *found->shape;
            for (const scene::Group& group : own.groups) {
                if (group.isSeeThrough == 0) continue;
                for (uint32_t i = group.firstFace; i < group.firstFace + group.faces; i++) own.faces[i].alpha = (uint16_t)(model.triangleAlpha[own.triangles[i]] & 0xFF);
            }
        }
        shape.faces = found->shape->faces.data();
        shape.uvs = found->shape->uvs.data();
        if (!moves) shape.vertices = found->shape->vertices.data();
    }
    if (found->hasOpaque) place(shape, *found, placement, reach, false);
    if (found->hasSeeThrough) place(shape, *found, placement, reach, true);
}

// ---- textures ------------------------------------------------------------------------------

int Live::textureOf(int id, const Texels& texels, bool isOpaque) {
    for (size_t i = 0; i < slots_.size(); i++) {
        if (slots_[i].id != id) continue;
        useTexture(slots_[i]);
        return (int)i;
    }
    const int pages = texels.length() == 64 * 64 ? 1 : 2;
    if (!texels.places || slots_.size() >= COLOR_PAGES * 8 || nextPage_ + pages > chain::PAGES) {
        counts.tooLarge++;
        return slots_.empty() ? -1 : 0;
    }
    slots_.push_back({id, texels, nextPage_, isOpaque, picture_});
    nextPage_ += pages;
    const int number = (int)slots_.size() - 1;
    upload(slots_.back(), (size_t)number);
    return number;
}

// The first time in a picture: as the game moves its pixels, or may have made it again
void Live::useTexture(Slot& slot) {
    if (slot.used == picture_) return;
    slot.used = picture_;
    const Texels now = client_.rasteriser.texelsOf(slot.id);
    if (now == nullptr || !now.places || now.length() != slot.texels.length()) return;
    if (now.isSame(slot.texels) && !client_.rasteriser.textures->moves(slot.id)) return;
    slot.texels = now;
    upload(slot, (size_t)(&slot - slots_.data()));
}

void Live::upload(const Slot& slot, size_t number) {
    counts.uploads++;
    const int length = slot.texels.length(), size = length == 64 * 64 ? 64 : 128;
    const uint64_t colorsAt = chain::TEXTURES * 32 + number * 4, pixelsAt = (uint64_t)slot.page * 32;  // in 64 words
    static uint64_t packet[(8 + 64 + 6 + 128 * 128 / 16 + 2) * 2];
    uint64_t* to = packet;
    const auto registers = [&](int count) {
        *to++ = (uint64_t)1 << 60 | 1 << 15 | (uint64_t)count;
        *to++ = 0xE;
    };
    const auto set = [&](uint64_t address, uint64_t value) {
        *to++ = value;
        *to++ = address;
    };
    const auto begin = [&](uint64_t at, int width, int kind, int across, int down) {
        registers(4);
        set(0x50, at << 32 | (uint64_t)width << 48 | (uint64_t)kind << 56);
        set(0x51, 0);
        set(0x52, (uint64_t)across | (uint64_t)down << 32);
        set(0x53, 0);
        *to++ = (uint64_t)2 << 58 | 1 << 15 | (uint64_t)(across * down * (kind == 0 ? 4 : 1) / 16);
        *to++ = 0;
    };
    begin(colorsAt, 1, 0, 16, 16);
    uint32_t* const colors = reinterpret_cast<uint32_t*>(to);
    for (int k = 0; k < 256; k++) {
        const uint32_t rgb = k < slot.texels.colors.length() ? (uint32_t)slot.texels.colors[k] : 0;
        const uint32_t alpha = slot.isOpaque || (rgb & 0xFFFFFF) != 0 ? 0x80000000 : 0;
        colors[(k & ~0x18) | (k & 8) << 1 | (k & 16) >> 1] = (rgb >> 16 & 0xFF) | (rgb & 0xFF00) | (rgb & 0xFF) << 16 | alpha;  // the chip has them in this order
    }
    to += 128;
    begin(pixelsAt, 2, 0x13, size, size);
    std::memcpy(to, slot.texels.places.data(), (size_t)length);
    to += length / 8;
    registers(1);
    set(0x3F, 0);
    if (!chain::room().hasRoom((size_t)(to - packet) * 8 + 16)) split();  // or it would be sent without what is seen through
    chain::direct(packet, (int)(to - packet) / 2);
    const uint64_t power = size == 64 ? 6 : 7;
    pieces_.setTexture(number, pixelsAt | (uint64_t)2 << 14 | (uint64_t)0x13 << 20 | power << 26 | power << 30 | (uint64_t)1 << 34 | colorsAt << 37 | (uint64_t)1 << 61);
}

// ---- triangles -----------------------------------------------------------------------------

void Live::copy(const Run& run, const scene::Corner* corners, size_t count) {
    for (int tries = 0; tries < 2; tries++) {
        if (pieces_.copy(chain::room(), corners, (int)count / 3, run.texture, run.isSeeThrough, !run.isGround && !run.isSeeThrough)) return;
        split();
    }
    counts.tooLarge++;
}

void Live::closeRun() {
    if (corners_.empty()) return;
    pieces_.counts.copied += (int)corners_.size() / 3;
    copy(run_, corners_.data(), corners_.size());
    corners_.clear();
}

void Live::add(const Run& run, scene::Corner (&corners)[3]) {
    std::vector<scene::Corner>* to = &corners_;
    // The ground leaves no depth: it can only hide what is there already, such as the ripples of a pond behind a hill.
    if (run.isGround && (lateLast_ != nullptr || !late_.empty())) drawLate();
    if (run.isSeeThrough) {
        to = &late_;
        if (lateRuns_.empty() || !(lateRuns_.back().run == run)) lateRuns_.push_back({run, 0});
    } else if (!(run == run_)) {
        closeRun();
        run_ = run;
    }
    // The chip knows 2047 pixels to each side of the picture's middle.
    const float middleX = (float)(client_.rasteriser.width / 2), middleY = (float)(client_.rasteriser.height / 2), REACH = 2000;
    const auto inside = [&](const scene::Corner& one, int side) { return side == 0 ? one.x - middleX + REACH : side == 1 ? REACH - one.x + middleX : side == 2 ? one.y - middleY + REACH : REACH - one.y + middleY; };
    bool isWhole = true;
    for (const scene::Corner& one : corners) isWhole &= std::fabs(one.x - middleX) <= REACH && std::fabs(one.y - middleY) <= REACH;
    if (isWhole) {  // nearly always
        to->insert(to->end(), corners, corners + 3);
        if (run.isSeeThrough) lateRuns_.back().corners += 3;
        return;
    }
    scene::Corner all[8], others[8];
    std::copy(corners, corners + 3, all);
    int count = 3;
    for (int side = 0; side < 4 && count >= 3; side++) {
        bool isInside = true;
        for (int i = 0; i < count; i++) isInside &= inside(all[i], side) >= 0;
        if (isInside) continue;
        int kept = 0;
        for (int i = 0; i < count; i++) {
            const scene::Corner &from = all[i], &next = all[i + 1 == count ? 0 : i + 1];
            const float here = inside(from, side), there = inside(next, side), part = here / (here - there);
            if (here >= 0) others[kept++] = from;
            if ((here >= 0) == (there >= 0)) continue;
            scene::Corner& cut = others[kept++];
            cut = from;
            cut.x += (next.x - from.x) * part;
            cut.y += (next.y - from.y) * part;
            cut.near += (next.near - from.near) * part;
            cut.s += (next.s - from.s) * part;
            cut.t += (next.t - from.t) * part;
            cut.q += (next.q - from.q) * part;
            for (int k = 0; k < 4; k++) cut.rgba[k] = (uint8_t)((float)from.rgba[k] + (float)(next.rgba[k] - from.rgba[k]) * part);
        }
        std::copy(others, others + kept, all);
        count = kept;
    }
    for (int i = 2; i < count; i++) {
        to->push_back(all[0]);
        to->push_back(all[i - 1]);
        to->push_back(all[i]);
        if (run.isSeeThrough) lateRuns_.back().corners += 3;
    }
}

void Live::addPlain(bool isFlat, int alpha, const Rasteriser::Point& a, const Rasteriser::Point& b, const Rasteriser::Point& c, int rgb, float bias, bool isGround) {
    const Scope scope(clocks::CHAIN);
    scene::Corner corners[3];
    const Rasteriser::Point* const from[3] = {&a, &b, &c};
    for (int i = 0; i < 3; i++) {
        const int color = isFlat ? rgb : client_.rasteriser.palette[from[i]->color & 0xFFFF];
        corners[i] = {(float)from[i]->x, (float)from[i]->y, from[i]->depth > 0 ? 16.0f / (float)from[i]->depth + bias * BIAS_UNIT : 0, {(uint8_t)(color >> 16), (uint8_t)(color >> 8), (uint8_t)color, (uint8_t)((256 - alpha) >> 1)}, 0, 0, 1, 0};
    }
    Run run;
    run.isGround = isGround;
    run.isSeeThrough = alpha != 0;
    add(run, corners);
}

bool Live::isReady(int texture) {
    if (texture == groundTexture_) return true;
    const Texels texels = client_.rasteriser.texelsOf(texture);
    if (texels == nullptr) return false;
    groundSlot_ = textureOf(texture, texels, client_.rasteriser.textures->info(texture).opaque);
    groundTexture_ = texture;
    return true;
}

void Live::addGround(const GroundCorner (&from)[3], int texture, float bias) {
    const Scope scope(clocks::CHAIN);
    scene::Corner corners[3];
    const float nearest = std::max(std::max(from[0].byDistance, from[1].byDistance), from[2].byDistance);
    for (int i = 0; i < 3; i++) {
        const GroundCorner& one = from[i];
        corners[i] = {one.x, one.y, one.near + bias * BIAS_UNIT, {(uint8_t)(one.color >> 16), (uint8_t)(one.color >> 8), (uint8_t)one.color, 128}, 0, 0, 1, 0};
        if (texture < 0) continue;
        corners[i].q = one.byDistance / nearest;
        corners[i].s = one.u * corners[i].q;
        corners[i].t = one.v * corners[i].q;
    }
    Run run;
    run.isGround = true;
    run.texture = texture < 0 ? -1 : groundSlot_;
    add(run, corners);
}

void Live::addTextured(const TriangleList::Triangle& triangle, int texture, const Texels& texels, float bias) {
    const Scope scope(clocks::CHAIN);
    ChipFiller::Vertex from[3];
    ChipFiller::convert(triangle, client_.rasteriser.palette, client_.rasteriser.centerX, client_.rasteriser.centerY, from);
    scene::Corner corners[3];
    for (int i = 0; i < 3; i++) {
        const ChipFiller::Vertex& one = from[i];
        corners[i] = {one.x, one.y, one.near + bias * BIAS_UNIT, {(uint8_t)one.red, (uint8_t)one.green, (uint8_t)one.blue, (uint8_t)((256 - triangle.alpha) >> 1)}, one.s, one.t, one.q, 0};
    }
    Run run;
    run.isGround = triangle.isGround;
    run.isSeeThrough = triangle.alpha != 0;
    run.texture = textureOf(texture, texels, client_.rasteriser.textures->info(texture).opaque);
    add(run, corners);
}
