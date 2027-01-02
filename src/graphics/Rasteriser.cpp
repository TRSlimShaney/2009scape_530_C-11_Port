#include "graphics/Rasteriser.h"

#include <cstring>

#include "cache/MediaFiles.h"

#include "client/Client.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

#include "config/ConsoleProfile.h"
#include "core/Errors.h"
#include "core/Arithmetic.h"
#include "core/ColorUtils.h"
#include "core/Random.h"
#include "graphics/ChipFiller.h"
#include "graphics/SceneSaver.h"
#include "graphics/SceneTaker.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/Textures.h"
#include "graphics/TriangleList.h"

namespace rt4 {


namespace {

typedef Rasteriser::Point Point;
typedef Rasteriser::Place Place;

// How far x (in 65536ths) goes with each row on the line between two points
int slope(const Point& from, const Point& to) { return from.y == to.y ? 0 : divide((to.x - from.x) << 16, to.y - from.y); }

// Calls row(y, from, to) for every row of the triangle from 0 up to height, with the pixels in it from
// "from" up to but not including "to".
template <typename Row>
void forAllRows(Point a, Point b, Point c, int height, Row row) {
    // From now on a is the top one.
    if (a.y > b.y || a.y > c.y) {
        const Point first = a;
        if (b.y <= c.y) {
            a = b;
            b = c;
            c = first;
        } else {
            a = c;
            c = b;
            b = first;
        }
    }
    if (a.y >= height) return;
    const int ab = slope(a, b), bc = slope(b, c), ac = slope(a, c);
    const int top = std::max(a.y, 0);
    const int bEnd = std::max(std::min(b.y, height), 0), cEnd = std::max(std::min(c.y, height), 0);

    // Two sides go down from a. The one that ends first goes on as b-c.
    const bool bIsFirst = bEnd < cEnd;
    Wrapping xOfB = Wrapping(a.x << 16) + Wrapping(ab) * (top - a.y);
    Wrapping xOfC = Wrapping(a.x << 16) + Wrapping(ac) * (top - a.y);
    int stepOfB = ab, stepOfC = ac;
    const int middle = bIsFirst ? bEnd : cEnd;
    const bool cIsLeft = top != middle ? ac < ab : bIsFirst ? ac > bc : bc > ab;
    const auto rows = [&](int from, int to) {
        for (int y = from; y < to; y++) {
            const int start = (cIsLeft ? xOfC : xOfB) >> 16, end = (cIsLeft ? xOfB : xOfC) >> 16;
            if (start < end) row(y, start, end);
            xOfB += stepOfB;
            xOfC += stepOfC;
        }
    };
    rows(top, middle);
    if (bIsFirst) {
        xOfB = Wrapping(b.x << 16) + Wrapping(bc) * (middle - std::min(b.y, middle));
        stepOfB = bc;
    } else {
        xOfC = Wrapping(c.x << 16) + Wrapping(bc) * (middle - std::min(c.y, middle));
        stepOfC = bc;
    }
    rows(middle, bIsFirst ? cEnd : bEnd);
}

// The same, for the part that is on a picture of this size
template <typename Row>
void forRows(const Point& a, const Point& b, const Point& c, int width, int height, Row row) {
    forAllRows(a, b, c, height, [&](int y, int from, int to) {
        from = std::max(from, 0);
        to = std::min(to, width);
        if (from < to) row(y, from, to);
    });
}

// The color at each pixel, in 1 / 2^bits
class Gradient {
public:
    Gradient(const Point& a, const Point& b, const Point& c, int bits) {
        const Wrapping abX = b.x - a.x, abY = b.y - a.y, acX = c.x - a.x, acY = c.y - a.y;
        const int area = abX * acY - acX * abY;
        isFlat_ = area == 0;
        if (isFlat_) return;
        const int ab = b.color - a.color, ac = c.color - a.color;
        perPixel_ = divide((ab * acY - ac * abY) << bits, area);
        perRow_ = divide((ac * abX - ab * acX) << bits, area);
        const Point& top = a.y <= b.y && a.y <= c.y ? a : b.y <= c.y ? b : c;
        origin_ = (top.color << bits) + perPixel_ - perPixel_ * top.x - perRow_ * top.y;
    }

    bool isLine() const { return isFlat_; }  // the three points are in a line
    int at(int x, int y) const { return origin_ + perPixel_ * x + perRow_ * y; }
    int perPixel() const { return perPixel_; }

private:
    bool isFlat_;
    Wrapping perPixel_, perRow_, origin_;
};

int part(int rgb, int of256) { return ((Wrapping(rgb & 0xFF00FF) * of256 >> 8) & 0xFF00FF) + ((Wrapping(rgb & 0xFF00) * of256 >> 8) & 0xFF00); }

template <int PIXELS, bool OPAQUE>
void drawShadedRow(const int* palette, int* pixels, int count, Wrapping color, Wrapping step, int alpha) {
    for (; count > 0; count -= PIXELS, pixels += PIXELS, color += step * PIXELS) {
        int rgb = palette[color >> 8 & 0xFFFF];
        if (!OPAQUE) rgb = part(rgb, 256 - alpha);
        const int length = std::min(count, PIXELS);
        for (int i = 0; i < length; i++) pixels[i] = OPAQUE ? rgb : rgb + part(pixels[i], alpha);
    }
}

struct Colors {  // of a texture's pixels
    explicit Colors(const Texels& texels) : colors(texels.colors.data()) {}
    const int* colors;
    int operator[](int i) const { return colors[i]; }
};
struct PlacedColors {
    explicit PlacedColors(const Texels& texels) : colors(texels.colors.data()), places(reinterpret_cast<const uint8_t*>(texels.places.data())) {}
    const int* colors;
    const uint8_t* places;
    int operator[](int i) const { return colors[places[i]]; }
};

// The texture's width and height are 1 << BITS. A place in it is one number: v from bit BITS on, u in
// the top bits, and below each the part of a pixel.
template <int BITS, bool OPAQUE>
struct TextureRow {
    static Wrapping place(int u, int v) { return (Wrapping(u) << (32 - 2 * BITS)) + v; }

    template <typename Pixels>
    static void draw(int* pixels, const Pixels& texels, int count, Wrapping at, Wrapping step, int light) {
        for (int i = 0; i < count; i++, at += step) {
            const int rgb = texels[(at & ((1 << BITS) - 1) << BITS) + ushr(at, 32 - BITS)];
            if (OPAQUE || rgb != 0) pixels[i] = (((Wrapping(rgb & 0xFF00FF) * light) & ~0xFF00FF) + ((Wrapping(rgb & 0xFF00) * light) & 0xFF0000)) >> 8;
        }
    }
};

struct Coordinates {
    int u, v;
};

// Finds the place in a texture for a pixel. There u is a / c and v is b / c; how these change by pixel
// and by row comes from the plane the texture is on.
struct TextureMap {
    struct Value {
        Wrapping atCenter;
        Wrapping perEight, perPixel, perRow;
    } a, b, c;

    TextureMap(const Place& p, const Place& m, const Place& n, bool forModel) {
        const struct Vector { Wrapping x, y, z; } corner = {p.x, p.y, p.z};
        const Vector mp = {p.x - m.x, p.y - m.y, p.z - m.z};
        const Vector pn = {n.x - p.x, n.y - p.y, n.z - p.z};
        a = value(pn.x * corner.y - pn.y * corner.x, pn.y * corner.z - pn.z * corner.y, pn.z * corner.x - pn.x * corner.z, forModel);
        b = value(mp.x * corner.y - mp.y * corner.x, mp.y * corner.z - mp.z * corner.y, mp.z * corner.x - mp.x * corner.z, forModel);
        c = value(mp.y * pn.x - mp.x * pn.y, mp.z * pn.y - mp.y * pn.z, mp.x * pn.z - mp.z * pn.x, forModel);
    }

    // The numbers can wrap around. Models and the ground lose different bits then.
    static Value value(Wrapping atCenter, Wrapping perPixel, Wrapping perRow, bool forModel) {
        const Wrapping perEight = perPixel << 8;
        return {atCenter << 14, perEight, forModel ? perEight >> 3 : perPixel << 5, perRow << 5};
    }

    // Of a pixel this far from the center
    struct Position {
        Wrapping a, b, c;

        void move(Wrapping byA, Wrapping byB, Wrapping byC) {
            a += byA;
            b += byB;
            c += byC;
        }
        template <int BITS>
        Coordinates coordinates() const {
            const int divisor = c >> 2 * BITS;
            if (divisor == 0) return {0, 0};
            return {divide(a, divisor), divide(b, divisor)};
        }
    };
    Position position(int x, int y) const {
        return {a.atCenter + a.perRow * y + a.perPixel * x, b.atCenter + b.perRow * y + b.perPixel * x, c.atCenter + c.perRow * y + c.perPixel * x};
    }
};

template <int BITS, bool OPAQUE, typename Pixels>
void drawGroundRow(int* pixels, const Pixels& texels, const TextureMap& map, int x, int y, int count, Wrapping light, Wrapping lightStep) {
    typedef TextureRow<BITS, OPAQUE> Row;
    TextureMap::Position position = map.position(x, y);
    const Coordinates start = position.coordinates<BITS>();
    position.move(map.a.perPixel * count, map.b.perPixel * count, map.c.perPixel * count);
    const Coordinates end = position.coordinates<BITS>();
    Wrapping at = Row::place(start.u, start.v);
    const Wrapping step = Row::place(divide(end.u - start.u, count), divide(end.v - start.v, count));
    for (; count > 0; count -= 8, pixels += 8, light += lightStep * 8, at += step * 8) Row::draw(pixels, texels, std::min(count, 8), at, step, light >> 8);
}

template <int BITS, bool OPAQUE, typename Pixels>
void drawModelRow(int* pixels, const Pixels& texels, const TextureMap& map, int x, int y, int count, Wrapping light, Wrapping lightStep) {
    typedef TextureRow<BITS, OPAQUE> Row;
    TextureMap::Position position = map.position(x, y);
    Coordinates start = position.coordinates<BITS>();
    for (; count > 0; count -= 8, pixels += 8, light += lightStep * 8) {
        position.move(map.a.perEight, map.b.perEight, map.c.perEight);
        const Coordinates end = position.coordinates<BITS>();
        const Wrapping step = Row::place((end.u - start.u) >> 3, (end.v - start.v) >> 3);
        // Most rows are longer than this, and a length that is known is faster.
        if (count >= 8) Row::draw(pixels, texels, 8, Row::place(start.u, start.v), step, light >> 8);
        else Row::draw(pixels, texels, count, Row::place(start.u, start.v), step, light >> 8);
        start = end;
    }
}

double channel(double p, double q, double hue) {
    if (hue * 6.0 < 1.0) return p + (q - p) * 6.0 * hue;
    if (hue * 2.0 < 1.0) return q;
    if (hue * 3.0 < 2.0) return p + (q - p) * (0.6666666666666666 - hue) * 6.0;
    return p;
}

} // namespace

Rasteriser::Rasteriser(Client& client) : client_(client), usesList(ConsoleProfile::isSd()) {}
Rasteriser::~Rasteriser() = default;

void Rasteriser::prepare() {
    width = client_.raster.clipRight - client_.raster.clipLeft;
    height = client_.raster.clipBottom - client_.raster.clipTop;
    origin_ = client_.raster.clipTop * client_.raster.width + client_.raster.clipLeft;
    resetCenter();
}

int Rasteriser::left() { return origin_ - top() * client_.raster.width; }
int Rasteriser::top() { return divide(origin_, client_.raster.width); }

void Rasteriser::setCenter(int x, int y) {
    centerX = x - left();
    centerY = y - top();
    setEdges();
}

void Rasteriser::setEdges() {
    screenLowerX = -centerX;
    screenUpperX = width - centerX;
    screenLowerY = -centerY;
    screenUpperY = height - centerY;
}

void Rasteriser::resetCenter() {
    centerX = width / 2;
    centerY = height / 2;
    setEdges();
}

// ---- the list ------------------------------------------------------------------------------

Rasteriser::Listing::Listing(Rasteriser& rasteriser) : rasteriser_(rasteriser), isOn_(rasteriser.usesList && !rasteriser.client_.gl.enabled && rasteriser.listPicture_ == nullptr) {
    if (!isOn_) return;
    if (!rasteriser_.list_) rasteriser_.list_.reset(new TriangleList());
    rasteriser_.listPicture_ = rasteriser_.client_.raster.pixels.data();
    rasteriser_.counts = Counts();
    if (rasteriser_.taker != nullptr) {
        rasteriser_.taker->begin();
        return;
    }
    if (!rasteriser_.chip_) rasteriser_.chip_.reset(new ChipFiller());
    rasteriser_.list_->hasDepths = rasteriser_.chip_->usesDepth = rasteriser_.usesDepth && rasteriser_.fillsAsChip;
    if (rasteriser_.chip_->usesDepth && !rasteriser_.leavesOut) rasteriser_.chip_->clearDepths(rasteriser_.width * rasteriser_.height);
    if (rasteriser_.saveTo_.empty() || !rasteriser_.chip_->usesDepth) return;
    rasteriser_.saver_.reset(new SceneSaver(rasteriser_.client_, rasteriser_.saveTo_));
    rasteriser_.saveTo_.clear();
}

Rasteriser::Listing::~Listing() {
    if (!isOn_) return;
    if (rasteriser_.taker != nullptr) {
        rasteriser_.taker->end();
        rasteriser_.listPicture_ = nullptr;
        return;
    }
    rasteriser_.fillList();
    rasteriser_.listPicture_ = nullptr;
    if (!rasteriser_.saver_) return;
    std::printf(rasteriser_.saver_->write() && rasteriser_.saver_->writePicture(rasteriser_.client_.raster.pixels.data() + rasteriser_.origin_, rasteriser_.client_.raster.width) ? "The scene is saved.\n" : "The scene could not be saved.\n");
    std::fflush(stdout);
    rasteriser_.saver_.reset();
}

// Something else may be drawn on a picture of its own in between.
bool Rasteriser::isListing() const { return listPicture_ != nullptr && client_.raster.pixels.data() == listPicture_; }

template <typename Add>
void Rasteriser::toList(Add add) {
    // The ground leaves no depth: it can only hide what is there already, such as the ripples of a pond behind a hill.
    if (isGround && list_->hasDepths && !isUnit_ && (waitsSeeThrough_ || (late_ && !late_->empty()))) fillList();
    list_->bias = depthBias;
    list_->isGround = isGround && list_->hasDepths;
    if (list_->hasDepths && modelsFilled_ != models_.size() && !isUnit_) {  // those before it come first
        if (!list_->addModels((int)models_.size())) fillList();
        else modelsFilled_ = models_.size();
    }
    if (list_->hasDepths && alpha != 0) {
        if (!late_) late_.reset(new TriangleList());
        late_->hasDepths = true;
        late_->bias = depthBias;
        if (add(*late_)) return;
        fillList();
        add(*late_);
        return;
    }
    if (add(*list_)) return;
    fillList();
    add(*list_);
}

// As they would have been drawn at once
void Rasteriser::fillList() {
    if (list_->empty() && models_.empty() && (!late_ || late_->empty())) return;
    counts.lists++;
    counts.bytes += list_->bytes();
    counts.textures += (int)list_->textures().size();
    if (leavesOut) {
        list_->clear();
        if (late_) late_->clear();
        models_.clear();
        waitsSeeThrough_ = false;
        modelsFilled_ = unitAt_ = 0;
        return;
    }
    if (fillsAsChip) return fillListAsChip();
    const int alphaNow = alpha;
    int* const pixels = client_.raster.pixels.data() + origin_;
    list_->forEach([&](const TriangleList::Triangle& each) {
        const Point &a = each.corners[0], &b = each.corners[1], &c = each.corners[2];
        alpha = each.alpha;
        if (each.kind != TriangleList::MARK && alpha != 0) counts.seeThrough++;
        switch (each.kind) {
            case TriangleList::FLAT:
                counts.flat++;
                drawTriangle(a, b, c, each.rgb);
                break;
            case TriangleList::SHADED:
                counts.shaded++;
                drawGouraudTriangle(a, b, c);
                break;
            case TriangleList::GROUND_TEXTURE:
            case TriangleList::MODEL_TEXTURE: {
                counts.textured++;
                const TriangleList::Texture& texture = list_->textures()[each.texture];
                drawTexture(a, b, c, each.p, each.m, each.n, texture.pixels, texture.id, each.kind == TriangleList::MODEL_TEXTURE);
                break;
            }
            case TriangleList::MODELS: break;  // only with fillsAsChip
            case TriangleList::MARK: pixels[a.y * client_.raster.width + a.x] |= MARK; break;
        }
    });
    alpha = alphaNow;
    list_->clear();
}

void Rasteriser::fillListAsChip() {
    chip_->pixels = chip_->cut = 0;
    const float biasNow = depthBias;
    fillAsChip(*list_);
    fillModels(models_.size());
    isUnit_ = true;
    const int alphaNow = alpha;
    for (const WholeModel& each : models_) {
        if (!each.hasSeeThrough) continue;
        depthBias = each.bias;
        counts.withSeeThrough++;
        if (saver_) saver_->addModel(each.model, each.view, each.bias, each.moves, true);
        each.model->drawAsUnit(client_, each.view, true);
    }
    alpha = alphaNow;
    depthBias = biasNow;
    isUnit_ = false;
    models_.clear();
    waitsSeeThrough_ = false;
    modelsFilled_ = unitAt_ = 0;
    if (late_ && !late_->empty()) {
        counts.bytes += late_->bytes();
        fillAsChip(*late_);
        late_->clear();
    }
    counts.chipPixels += chip_->pixels;
    counts.chipCut += chip_->cut;
    list_->clear();
}

void Rasteriser::fillAsChip(const TriangleList& list) {
    const ChipFiller::Picture picture = {client_.raster.pixels.data() + origin_, client_.raster.width, width, height, centerX, centerY};
    list.forEach([&](const TriangleList::Triangle& each) {
        if (each.kind == TriangleList::MARK) {
            picture.pixels[each.corners[0].y * picture.stride + each.corners[0].x] |= MARK;
            return;
        }
        if (each.kind == TriangleList::MODELS) return fillModels((size_t)each.rgb);
        const bool isTextured = each.kind == TriangleList::GROUND_TEXTURE || each.kind == TriangleList::MODEL_TEXTURE;
        (isTextured ? counts.textured : each.kind == TriangleList::FLAT ? counts.flat : counts.shaded)++;
        counts.seeThrough += each.alpha != 0;
        ChipFiller::Texture texture;
        if (isTextured) {
            const TriangleList::Texture& from = list.textures()[each.texture];
            texture.texels = from.pixels.colors.data();
            texture.places = reinterpret_cast<const uint8_t*>(from.pixels.places.data());
            texture.size = textures->getSize(from.id);
            texture.opaque = textures->info(from.id).opaque;
        }
        if (saver_) saver_->addTriangle(each, chip_->outline(picture, each, palette), isTextured ? list.textures()[each.texture].pixels : Texels(), texture.opaque);
        chip_->fill(picture, each, texture, palette);
    });
}

void Rasteriser::addModel(const Ref<SoftwareModel>& model, const ModelView& view, bool hasSeeThrough, bool moves) {
    models_.push_back({model, view, depthBias, moves, hasSeeThrough});
    waitsSeeThrough_ |= hasSeeThrough;
}

bool Rasteriser::saveScene(const std::string& path) {
    if (!usesDepth || !fillsAsChip || !usesList || client_.gl.enabled) return false;
    saveTo_ = path;
    return true;
}

Texels Rasteriser::texelsOf(int texture) { return textures->getMovingPixels(texture, brightness_); }

void Rasteriser::fillModels(size_t end) {
    isUnit_ = true;
    const int alphaNow = alpha;
    for (; unitAt_ < end; unitAt_++) {
        const WholeModel& each = models_[unitAt_];
        depthBias = each.bias;
        counts.models++;
        if (saver_) saver_->addModel(each.model, each.view, each.bias, each.moves, false);
        each.model->drawAsUnit(client_, each.view, false);
    }
    alpha = alphaNow;
    isUnit_ = false;
}

void Rasteriser::toChip(int kind, const Point& a, const Point& b, const Point& c, int rgb, const Place* places, int texture, const Texels* texels) {
    TriangleList::Triangle one = {(TriangleList::Kind)kind, alpha, {a, b, c}, rgb, 0, {}, {}, {}, false, (int16_t)(depthBias * 16)};
    ChipFiller::Texture from;
    if (places != nullptr) {
        one.p = places[0];
        one.m = places[1];
        one.n = places[2];
        from.texels = texels->colors.data();
        from.places = reinterpret_cast<const uint8_t*>(texels->places.data());
        from.size = textures->getSize(texture);
        from.opaque = textures->info(texture).opaque;
    }
    counts.modelTriangles++;
    chip_->fill({client_.raster.pixels.data() + origin_, client_.raster.width, width, height, centerX, centerY}, one, from, palette);
}

void Rasteriser::mark(int x, int y) {
    if (!isListing()) {
        client_.raster.pixels[origin_ + y * client_.raster.width + x] |= MARK;
        return;
    }
    if (taker != nullptr) return;
    TriangleList::Triangle one = {};
    one.kind = TriangleList::MARK;
    one.corners[0] = {x, y, 0};
    toList([&](TriangleList& list) { return list.add(one); });
}

// ---- triangles -----------------------------------------------------------------------------

void Rasteriser::fillTriangle(const Point& a, const Point& b, const Point& c, int rgb, bool isInside) {
    if (!isListing()) return drawTriangle(a, b, c, rgb);
    if (isUnit_) return toChip(TriangleList::FLAT, a, b, c, rgb, nullptr, 0, nullptr);
    if (!isInside && isNowhere(a, b, c)) {
        counts.leftOut++;
        return;
    }
    if (taker != nullptr) return taker->addPlain(true, alpha, a, b, c, rgb, depthBias, isGround);
    toList([&](TriangleList& list) { return list.addPlain(true, alpha, a, b, c, rgb); });
}

void Rasteriser::fillGouraudTriangle(const Point& a, const Point& b, const Point& c, bool isInside) {
    if (!isListing()) return drawGouraudTriangle(a, b, c);
    if (isUnit_) return toChip(TriangleList::SHADED, a, b, c, 0, nullptr, 0, nullptr);
    if (!isInside && isNowhere(a, b, c)) {
        counts.leftOut++;
        return;
    }
    if (taker != nullptr) return taker->addPlain(false, alpha, a, b, c, 0, depthBias, isGround);
    toList([&](TriangleList& list) { return list.addPlain(false, alpha, a, b, c, 0); });
}

void Rasteriser::drawTriangle(const Point& a, const Point& b, const Point& c, int rgb) {
    int* const pixels = client_.raster.pixels.data() + origin_;
    const int stride = client_.raster.width;
    if (alpha == 0) {
        forRows(a, b, c, width, height, [=](int y, int from, int to) { std::fill(pixels + y * stride + from, pixels + y * stride + to, rgb); });
    } else if (alpha == 254) {
        const int* const end = client_.raster.pixels.end();
        forRows(a, b, c, width, height, [=](int y, int from, int to) {
            int* const row = pixels + y * stride;
            const int middle = to - ((to - from) & 3);
            std::fill(row + from, row + middle, rgb);
            for (int x = middle; x < to && row + x + 1 < end; x++) row[x] = row[x + 1];
        });
    } else {
        const int kept = alpha, added = part(rgb, 256 - alpha);
        forRows(a, b, c, width, height, [=](int y, int from, int to) {
            int* const row = pixels + y * stride;
            for (int x = from; x < to; x++) row[x] = added + part(row[x], kept);
        });
    }
}

void Rasteriser::drawGouraudTriangle(const Point& a, const Point& b, const Point& c) {
    const Gradient color(a, b, c, 8);
    if (color.isLine()) return;
    const auto draw = smoothShading ? alpha == 0 ? drawShadedRow<1, true> : drawShadedRow<1, false> : alpha == 0 ? drawShadedRow<4, true> : drawShadedRow<4, false>;
    int* const pixels = client_.raster.pixels.data() + origin_;
    const int* const colors = palette.data();
    const int stride = client_.raster.width;
    forRows(a, b, c, width, height, [&](int y, int from, int to) { draw(colors, pixels + y * stride + from, to - from, color.at(from, y), color.perPixel(), alpha); });
}

namespace {

template <typename Pixels>
void fillWithTexture(Client& client, const Point& a, const Point& b, const Point& c, const TextureMap& map, const Pixels& texels, int texture, bool onModel, int* pixels) {
    const Gradient light(a, b, c, 9);
    if (light.isLine()) return;
    const Rasteriser& rasteriser = client.rasteriser;
    const bool small = rasteriser.textures->getSize(texture) == 64;
    const bool opaque = rasteriser.textures->info(texture).opaque;
    const auto draw = onModel ? small ? opaque ? drawModelRow<6, true, Pixels> : drawModelRow<6, false, Pixels> : opaque ? drawModelRow<7, true, Pixels> : drawModelRow<7, false, Pixels>
                              : small ? opaque ? drawGroundRow<6, true, Pixels> : drawGroundRow<6, false, Pixels> : opaque ? drawGroundRow<7, true, Pixels> : drawGroundRow<7, false, Pixels>;
    const int stride = client.raster.width, centerX = rasteriser.centerX, centerY = rasteriser.centerY;
    forRows(a, b, c, rasteriser.width, rasteriser.height, [&](int y, int from, int to) {
        draw(pixels + y * stride + from, texels, map, from - centerX, y - centerY, to - from, light.at(from, y), light.perPixel());
    });
}

Point withAverageColor(Client& client, const Point& point, int texture) {
    return {point.x, point.y, colors::shade(client.rasteriser.textures->info(texture).averageColor, point.color), point.depth};
}

} // namespace

void Rasteriser::drawTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, const Texels& texels, int texture, bool onModel) {
    int* const pixels = client_.raster.pixels.data() + origin_;
    const TextureMap map(p, m, n, onModel);
    if (texels.places) fillWithTexture(client_, a, b, c, map, PlacedColors(texels), texture, onModel, pixels);
    else fillWithTexture(client_, a, b, c, map, Colors(texels), texture, onModel, pixels);
}

void Rasteriser::fillTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, const Texels& texels, int texture, bool onModel) {
    if (!isListing()) return drawTexture(a, b, c, p, m, n, texels, texture, onModel);
    if (isUnit_) {
        const Place places[] = {p, m, n};
        return toChip(TriangleList::MODEL_TEXTURE, a, b, c, 0, places, texture, &texels);
    }
    if (isNowhere(a, b, c)) {
        counts.leftOut++;
        return;
    }
    const TriangleList::Triangle one = {onModel ? TriangleList::MODEL_TEXTURE : TriangleList::GROUND_TEXTURE, alpha, {a, b, c}, 0, 0, p, m, n, isGround, 0};
    if (taker != nullptr) return taker->addTextured(one, texture, texels, depthBias);
    toList([&](TriangleList& list) { return list.addTextured(one, texture, texels); });
}

void Rasteriser::fillGroundTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture) {
    const Texels texels = textures->getMovingPixels(texture, brightness_);
    if (texels != nullptr) {
        fillTexture(a, b, c, p, m, n, texels, texture, false);
    } else {
        fillGouraudTriangle(withAverageColor(client_, a, texture), withAverageColor(client_, b, texture), withAverageColor(client_, c, texture));
    }
}

void Rasteriser::fillModelTexture(const Point& a, const Point& b, const Point& c, const Place& p, const Place& m, const Place& n, int texture) {
    const Texels texels = textures->getMovingPixels(texture, brightness_);
    if (texels != nullptr && alpha <= 10) {
        fillTexture(a, b, c, p, m, n, texels, texture, true);
    } else {
        replacedTexture = true;
        fillGouraudTriangle(withAverageColor(client_, a, texture), withAverageColor(client_, b, texture), withAverageColor(client_, c, texture));
    }
}

void Rasteriser::fillMask(const Array<int8_t>& pixels, int width, const Point& a, const Point& b, const Point& c) {
    int8_t* const first = pixels.data();
    const int length = pixels.length();
    forAllRows(a, b, c, std::numeric_limits<int>::max(), [=](int y, int from, int to) {
        const int start = y * width + from, end = y * width + to;
        if (start < 0 || end > length) throw BoundsError(std::to_string(start) + " to " + std::to_string(end) + " of " + std::to_string(length));
        std::fill(first + start, first + end, (int8_t)1);
    });
}

void Rasteriser::setBrightness(float brightness) {
    // As in the original game, it is a little different every time.
    // Not on a console, where the colors are kept (MediaFiles).
    brightness_ = ConsoleProfile::isOn() ? brightness : (float)((double)brightness + randomDouble() * 0.03 - 0.015);
    MediaFiles& media = client_.mediaFiles;
    const int id = MediaTables::PALETTE + truncToInt(brightness_ * 100.0f + 0.5f), length = palette.length() * 4;
    const Array<int8_t> kept = ConsoleProfile::isOn() ? media.read(MediaFiles::TABLE, id, 0) : nullptr;
    if (kept != nullptr && kept.length() == length) {
        std::memcpy(palette.data(), kept.data(), (size_t)length);
        return;
    }
    makePalette();
    if (ConsoleProfile::isOn()) media.write(MediaFiles::TABLE, id, 0, palette.data(), length);
}

void Rasteriser::makePalette() {
    int* color = palette.data();
    for (int i = 0; i < 512; i++) {
        const double hue = (i >> 3) / 64.0 + 0.0078125;
        const double saturation = (i & 7) / 8.0 + 0.0625;
        for (int j = 0; j < 128; j++) {
            const double lightness = j / 128.0;
            const double q = lightness < 0.5 ? lightness * (saturation + 1.0) : lightness + saturation - lightness * saturation;
            const double p = lightness * 2.0 - q;
            const auto level = [&](double ofHue) { return truncToInt(std::pow(channel(p, q, ofHue), (double)brightness_) * 256.0); };
            const double redHue = hue + 0.3333333333333333, blueHue = hue - 0.3333333333333333;
            const int red = level(redHue > 1.0 ? redHue - 1.0 : redHue);
            const int green = level(hue);
            const int blue = level(blueHue < 0.0 ? blueHue + 1.0 : blueHue);
            // 0 is see-through on a sprite.
            *color++ = std::max((red << 16) + (green << 8) + blue, 1);
        }
    }
}

} // namespace rt4
