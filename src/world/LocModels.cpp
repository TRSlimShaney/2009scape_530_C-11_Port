#include "world/LocModels.h"

#include <algorithm>
#include <cstdint>
#include <tuple>
#include <unordered_map>

#include "cache/Js5.h"
#include "cache/MediaFiles.h"
#include "client/Client.h"
#include "config/Animation.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "core/ObjectCache.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/RawModel.h"
#include "graphics/SimpleModels.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareModel.h"
#include "world/LeaningModel.h"
#include "world/MapLocs.h"

namespace rt4 {

namespace {

struct StillModel : Object {
    explicit StillModel(const LocModel& model) : model(model) {}
    const LocModel model;
};

int64_t keyOf(const LocType& type, int shape, int rotation) { return (int64_t)((type.id << 10) + rotation + (type.shapes.empty() ? 0 : shape << 3)); }

// These have a turn of an eighth, too.
bool isDiagonalScenery(int shape, int rotation) { return shape == LocType::CENTREPIECE_STRAIGHT && rotation > 3; }
bool isDiagonalDecor(int shape, int rotation) { return shape == LocType::WALLDECOR_STRAIGHT_XOFFSET && rotation > 3; }
bool isMirrored(const LocType& type, int shape, int rotation) { return type.mirror != (shape == LocType::WALL_L && rotation > 3); }

int ambientOf(const LocType& type) { return type.ambient + 64; }
int contrastOf(const LocType& type) { return type.contrast * 5 + 768; }

// The models it is made of; none if it doesn't have this shape
ArrayView<const int> modelsOf(const LocType& type, int shape) {
    if (type.shapes.empty()) return shape == LocType::CENTREPIECE_STRAIGHT ? ArrayView<const int>(type.models) : ArrayView<const int>();
    for (int i = 0; i < type.shapes.length(); i++) {
        if (type.shapes[i] == shape) return ArrayView<const int>(&type.models.at(i), 1);
    }
    return ArrayView<const int>();
}

// load(id) may return null, and then there is no model.
template <typename Load>
Ref<RawModel> putTogether(ArrayView<const int> ids, Load load) {
    const int count = ids.length();
    UniqueArray<Ref<RawModel>> parts(count);
    for (int i = 0; i < count; i++) {
        parts[i] = load(ids[i]);
        if (parts[i] == nullptr) return nullptr;
    }
    return count == 1 ? parts[0] : makeRef<RawModel>(parts, count);
}

bool isResized(const LocType& type) { return type.resizex != 128 || type.resizey != 128 || type.resizez != 128; }
bool isMoved(const LocType& type) { return type.xoff != 0 || type.yoff != 0 || type.zoff != 0; }

} // namespace

struct LocModels::Hidden {
    ObjectCache<Ref<Entity>> sources{500};  // by what they are made of; for SD each is a RawModel, for HD a GlModel
    ObjectCache<Ref<Object>> still{400};    // by keyOf; on level ground. The original kept 30, and made the others again
    ObjectCache<Ref<Entity>> moving{50};    // the same, before they move
    std::unordered_map<int64_t, Ref<SoftwareModel>> decorations;  // see getDecoration; by keyOf
    std::unordered_map<int64_t, LocSize> sizes;  // by keyOf
};

namespace {

typedef LocModels::Hidden Hidden;

// How simple its model is
enum Detail { WHOLE, SIMPLE, DECORATION };

const int64_t SIMPLE_KEY = INT64_C(1) << 61;  // times the detail: tells the simpler models from the others

Detail detailOf(Client& client, const LocType& type, int shape) {
    if (!client.simpleModels.isOn) return WHOLE;
    return type.isDecoration(shape) ? DECORATION : type.mayBeSimple(shape) ? SIMPLE : WHOLE;
}

Ref<RawModel> load(Client& client, int id, Detail detail) {
    Js5& models = *client.locTypes.modelsArchive;
    return detail != WHOLE ? client.simpleModels.get(models, id & 0xFFFF, detail == SIMPLE ? SimpleModel::SCENERY : SimpleModel::DECORATION) : RawModel::create(models, id & 0xFFFF);
}

Ref<RawModel> makeRawModel(Client& client, Hidden& my, const LocType& type, int shape, int rotation) {
    const ArrayView<const int> ids = modelsOf(type, shape);
    if (ids.length() == 0) return nullptr;
    const bool isMirror = isMirrored(type, shape, rotation);
    const Detail detail = detailOf(client, type, shape);
    const Ref<RawModel> source = putTogether(ids, [&](int id) {
        const int64_t key = id + (isMirror ? 65536 : 0) + detail * SIMPLE_KEY;
        Ref<RawModel> part = castRef<RawModel>(my.sources.get(key));
        if (part == nullptr) {
            part = load(client, id, detail);
            if (part == nullptr) return part;
            if (isMirror) part->mirrorZ();
            my.sources.put(part, key);
        }
        return part;
    });
    if (source == nullptr) return nullptr;

    const Ref<RawModel> model = source->copy(rotation == 0 && !isResized(type) && !isMoved(type), type.colors.from == nullptr, type.colors.texturesFrom == nullptr);
    if (isDiagonalDecor(shape, rotation)) {
        model->rotateY(256);
        model->translate(45, 0, -45);
    }
    switch (rotation & 3) {
        case 1: model->rotateCounterClockwise(); break;
        case 2: model->rotate180(); break;
        case 3: model->rotateClockwise(); break;
        default: break;
    }
    type.colors.apply(client, *model);
    if (isResized(type)) model->resize(type.resizex, type.resizey, type.resizez);
    if (isMoved(type)) model->translate(type.xoff, type.yoff, type.zoff);
    return model;
}

Ref<GlModel> makeGlModel(Client& client, Hidden& my, const LocType& type, int shape, int rotation, bool moves) {
    const ArrayView<const int> ids = modelsOf(type, shape);
    if (ids.length() == 0) return nullptr;
    const int ambient = ambientOf(type), contrast = contrastOf(type);
    int64_t key = 0;
    for (const int id : ids) key = key * INT64_C(67783) + id;
    const Detail detail = detailOf(client, type, shape);
    if (moves) key = type.shapes.empty() ? ~key : key + 65536;
    key ^= detail * SIMPLE_KEY;
    Ref<GlModel> source = castRef<GlModel>(my.sources.get(key));
    if (source == nullptr) {
        const Ref<RawModel> raw = putTogether(ids, [&](int id) { return load(client, id, detail); });
        if (raw == nullptr) return nullptr;
        source = makeRef<GlModel>(client, *raw, ambient, contrast, moves);
        my.sources.put(source, key);
    }

    const bool isMirror = isMirrored(type, shape, rotation);
    GlModel::Changes changes;
    changes.horizontal = rotation != 0 || type.resizex != 128 || type.resizez != 128 || type.xoff != 0 || type.zoff != 0 || isMirror;
    changes.vertical = type.resizey != 128 || type.yoff != 0;
    changes.colors = type.colors.from != nullptr;
    changes.textures = type.colors.texturesFrom != nullptr;
    changes.triangles = isMirror;
    changes.normals = rotation != 0 || isMirror;
    changes.ambient = source->ambient() != ambient;
    changes.contrast = source->contrast() != contrast;
    const Ref<GlModel> model = source->copyWith(client, changes);
    if (isMirror) model->mirrorZ();
    if (isDiagonalDecor(shape, rotation)) {
        model->rotateEighth();
        model->translate(45, 0, -45);
    }
    model->turnQuarters(-rotation & 3, true);
    type.colors.applyWithoutPalette(client, *model);  // as in the original
    if (isResized(type)) model->resize(type.resizex, type.resizey, type.resizez);
    if (isMoved(type)) model->translate(type.xoff, type.yoff, type.zoff);
    if (changes.ambient) model->setAmbient(ambient);
    if (changes.contrast) model->setContrast(contrast);
    return model;
}

LocModel getStillGl(Client& client, Hidden& my, const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    const int64_t key = keyOf(type, shape, rotation);
    Ref<StillModel> still = castRef<StillModel>(my.still.get(key));
    if (still == nullptr) {
        const Ref<GlModel> made = makeGlModel(client, my, type, shape, rotation, false);
        if (made == nullptr) return LocModel();
        if (isDiagonalScenery(shape, rotation)) made->rotateY(256);
        still = makeRef<StillModel>(LocModel{made, castsShadow ? made->createShadow(client, spareShadow) : Ref<SoftwareIndexedSprite>()});
        my.still.put(still, key);
    }
    const Ref<GlModel> level = castRef<GlModel>(still->model.entity);
    const bool isSkewed = type.hillskewType != hillskew::NONE;
    GlModel::Changes changes;
    changes.horizontal = type.hillskewType == hillskew::TILT;
    changes.vertical = isSkewed;
    changes.merges = merges;
    const Ref<GlModel> model = level->copyWith(client, changes);
    if (isSkewed) model->putOnTerrain(type.hillskewType, type.hillskewAmount, level->bounds(), *site.heights, heightsAbove, site.fineX, site.height, site.fineY);
    int unneeded = GlModel::COLORS | GlModel::NORMALS | GlModel::BONES;
    if (type.interactable == 0) unneeded |= GlModel::TRIANGLES;
    if (type.interactable == 0 && !type.dynamic) unneeded |= GlModel::VERTICES;
    model->release(client, unneeded, false);
    model->isMergeable = merges;
    return {model, still->model.shadow};
}

// It leans as the ground does in the middle of its tile. A tile can be twisted, too, which doesn't matter for something small.
Ref<Entity> getDecoration(Client& client, Hidden& my, const LocType& type, int shape, int rotation, const LocSite& site) {
    Ref<SoftwareModel>& model = my.decorations[keyOf(type, shape, rotation)];
    if (model == nullptr) {
        const Ref<RawModel> raw = makeRawModel(client, my, type, shape, rotation);
        if (raw == nullptr) return nullptr;
        raw->removeBones();
        model = makeRef<SoftwareModel>(client, *raw, ambientOf(type), contrastOf(type), -50, -10, -50);
        SoftwareModel::Packing packing;
        model->pack(packing);
    }
    if (type.hillskewType == hillskew::NONE) return model;
    const int x = site.fineX >> 7, y = site.fineY >> 7;
    const Grid<int>& heights = *site.heights;
    const int southWest = heights.at(x, y), southEast = heights.at(x + 1, y), northWest = heights.at(x, y + 1), northEast = heights.at(x + 1, y + 1);
    const int leanX = (southEast + northEast - southWest - northWest) * 256, leanZ = (northWest + northEast - southWest - southEast) * 256;
    if (leanX == 0 && leanZ == 0) return model;
    return makeRef<LeaningModel>(model, leanX, leanZ);
}

// On level ground; a RawModel if it is to be merged
Ref<Entity> levelSoftware(Client& client, Hidden& my, const LocType& type, int shape, int rotation, bool merges) {
    const int64_t key = keyOf(type, shape, rotation) | (merges ? INT64_MIN : 0);
    Ref<Entity> level = castRef<Entity>(my.still.get(key));
    if (level == nullptr) {
        const Ref<RawModel> raw = makeRawModel(client, my, type, shape, rotation);
        if (raw == nullptr) return nullptr;
        raw->removeBones();
        if (isDiagonalScenery(shape, rotation)) raw->rotateY(256);
        if (merges) {
            raw->ambient = (int16_t)ambientOf(type);
            raw->contrast = (int16_t)contrastOf(type);
            raw->calculateNormals();
            level = raw;
        } else {
            level = makeRef<SoftwareModel>(client, *raw, ambientOf(type), contrastOf(type), -50, -10, -50);
        }
        my.still.put(level, key);
    }
    return level;
}

Ref<Entity> getStillSoftware(Client& client, Hidden& my, const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, bool merges) {
    if (detailOf(client, type, shape) == DECORATION) return getDecoration(client, my, type, shape, rotation, site);
    const Ref<Entity> level = levelSoftware(client, my, type, shape, rotation, merges);
    if (level == nullptr) return nullptr;
    const bool isSkewed = type.hillskewType != hillskew::NONE;
    if (merges) {
        const Ref<RawModel> model = castRef<RawModel>(level)->copyForMerging();
        return isSkewed ? model->copyOnTerrain(type.hillskewType, type.hillskewAmount, *site.heights, heightsAbove, site.fineX, site.height, site.fineY) : model;
    }
    if (!isSkewed) return level;
    return castRef<SoftwareModel>(level)->onTerrain(type.hillskewType, type.hillskewAmount, *site.heights, heightsAbove, site.fineX, site.height, site.fineY, false);
}

} // namespace

LocModels::LocModels(Client& client) : client_(client), hidden(new Hidden()) {}
LocModels::~LocModels() = default;

LocModel LocModels::getStill(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, bool merges, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    Hidden& my = *hidden;
    merges &= type.computeVertexColors;
    if (client_.gl.enabled) return getStillGl(client_, my, type, shape, rotation, site, heightsAbove, merges, castsShadow, spareShadow);
    return {getStillSoftware(client_, my, type, shape, rotation, site, heightsAbove, merges), nullptr};
}

LocModel LocModels::getMoving(const LocType& type, int shape, int rotation, const LocSite& site, const Grid<int>* heightsAbove, const AnimationFrame& at, bool castsShadow, const Ref<SoftwareIndexedSprite>& spareShadow) {
    Hidden& my = *hidden;
    const bool isGl = client_.gl.enabled;
    const int64_t key = keyOf(type, shape, rotation);
    Ref<Model> still = castRef<Model>(my.moving.get(key));
    if (still == nullptr) {
        if (isGl) {
            const Ref<GlModel> made = makeGlModel(client_, my, type, shape, rotation, true);
            if (made == nullptr) return LocModel();
            made->createBones();
            made->release(client_, 0, true);
            still = made;
        } else {
            const Ref<RawModel> raw = makeRawModel(client_, my, type, shape, rotation);
            if (raw == nullptr) return LocModel();
            still = makeRef<SoftwareModel>(client_, *raw, ambientOf(type), contrastOf(type), -50, -10, -50);
        }
        my.moving.put(still, key);
    }
    Ref<Model> model = at.seq->animateLoc(client_, still, at.frame, at.nextFrame, at.time, rotation);
    if (isDiagonalScenery(shape, rotation)) model->rotateY(256);
    LocModel result;
    if (isGl && castsShadow) result.shadow = castRef<GlModel>(model)->createShadow(client_, spareShadow);
    if (type.hillskewType != hillskew::NONE) {
        if (isGl) castRef<GlModel>(model)->putOnTerrain(type.hillskewType, type.hillskewAmount, still->bounds(), *site.heights, heightsAbove, site.fineX, site.height, site.fineY);
        else model = castRef<SoftwareModel>(model)->onTerrain(type.hillskewType, type.hillskewAmount, *site.heights, heightsAbove, site.fineX, site.height, site.fineY, true);
    }
    result.entity = model;
    return result;
}

void LocModels::prepareStill(const LocType& type, int shape, int rotation) {
    if (!client_.gl.enabled && detailOf(client_, type, shape) != DECORATION) levelSoftware(client_, *hidden, type, shape, rotation, type.computeVertexColors);
}

void LocModels::keepSources(const LocType& type, int shape) {
    MediaFiles& media = client_.mediaFiles;
    const Detail detail = detailOf(client_, type, shape);
    for (const int number : modelsOf(type, shape)) {
        const int id = number & 0xFFFF, source = client_.locTypes.modelsArchive->getGroupChecksum(id);
        // An empty simpler one says that the whole one is used.
        const int simple = detail != WHOLE ? media.lengthInPlace(detail == SIMPLE ? MediaFiles::SCENERY_MODEL : MediaFiles::DECORATION_MODEL, id, source) : 0;
        if (simple == -1 || (simple == 0 && media.lengthInPlace(MediaFiles::MODEL, id, source) == -1)) load(client_, id, detail);
    }
}

bool LocModels::isSizeEnough(const LocType& type) {
    if (type.hillskewType == hillskew::NONE) return true;
    return (type.hillskewType == hillskew::FOLLOW || type.hillskewType == hillskew::FOLLOW_AT_FOOT) && type.supportitems != 1;  // items lie on top of it
}

const LocSize& LocModels::sizeOf(const LocType& type, int shape, int rotation) {
    Hidden& my = *hidden;
    // Most are as large in every direction
    if (!isResized(type) && !isMoved(type)) rotation = rotation > 3 ? 4 : 0;
    const int64_t key = keyOf(type, shape, rotation);
    const auto known = my.sizes.find(key);
    if (known != my.sizes.end()) return known->second;
    LocSize size = {type.id, (int8_t)shape, (int8_t)rotation, 0, 0, 0, 0};
    const Ref<RawModel> model = makeRawModel(client_, my, type, shape, rotation);
    if (model != nullptr) {
        if (isDiagonalScenery(shape, rotation)) model->rotateY(256);
        const Bounds& bounds = model->bounds();
        size.exists = 1;
        size.minY = bounds.minY;
        size.radius = bounds.radius;
    }
    return my.sizes[key] = size;
}

std::vector<LocSize> LocModels::sizes() const {
    std::vector<LocSize> all;
    for (const auto& each : hidden->sizes) all.push_back(each.second);
    std::sort(all.begin(), all.end(), [](const LocSize& a, const LocSize& b) { return std::tie(a.id, a.shape, a.rotation) < std::tie(b.id, b.shape, b.rotation); });
    return all;
}

void LocModels::giveSizes(const std::vector<LocSize>& sizes) {
    for (const LocSize& size : sizes) hidden->sizes[keyOf(*client_.locTypes.get(size.id), size.shape, size.rotation)] = size;
}

void LocModels::clearSizes() { std::unordered_map<int64_t, LocSize>().swap(hidden->sizes); }

void LocModels::clear() {
    Hidden& my = *hidden;
    my.sources.clear();
    my.still.clear();
    my.moving.clear();
    clearDecorations(false);
}

void LocModels::clearStill() { hidden->still.clear(); }
void LocModels::clearDecorations(bool all) {
    auto& kept = hidden->decorations;
    for (auto each = kept.begin(); each != kept.end();) {
        if (all || each->second == nullptr || each->second->references() == 1) each = kept.erase(each);
        else ++each;
    }
}
void LocModels::clearSources() { hidden->sources.clear(); }

void LocModels::clean(int maxAge) {
    Hidden& my = *hidden;
    my.sources.clean(maxAge);
    my.still.clean(maxAge);
    my.moving.clean(maxAge);
}

void LocModels::removeOld() {
    Hidden& my = *hidden;
    my.sources.removeOld();
    my.still.removeOld();
    my.moving.removeOld();
}

} // namespace rt4
