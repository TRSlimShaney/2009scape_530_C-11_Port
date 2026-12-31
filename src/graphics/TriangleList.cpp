#include "graphics/TriangleList.h"

namespace rt4 {

namespace {

class Writer {
public:
    explicit Writer(uint16_t* at) : at_(at) {}
    void put16(int value) { *at_++ = (uint16_t)value; }
    void put32(int value) {
        put16(value);
        put16(value >> 16);
    }
    void put(int value, bool wide) { wide ? put32(value) : put16(value); }
    const uint16_t* at() const { return at_; }

private:
    uint16_t* at_;
};

class Reader {
public:
    explicit Reader(const uint16_t* at) : at_(at) {}
    int get16() { return *at_++; }
    int get32() {
        const uint32_t low = *at_++;
        return (int)(low | (uint32_t)*at_++ << 16);
    }
    int getPlace(bool wide) { return wide ? get32() : (int16_t)get16(); }
    int getColor(bool wide) { return wide ? get32() : get16(); }
    const uint16_t* at() const { return at_; }

private:
    const uint16_t* at_;
};

bool hasTexture(int kind) { return kind == TriangleList::GROUND_TEXTURE || kind == TriangleList::MODEL_TEXTURE; }

} // namespace

bool TriangleList::addPlain(bool isFlat, int alpha, const Rasteriser::Point& a, const Rasteriser::Point& b, const Rasteriser::Point& c, int rgb) {
    if (used_ + LONGEST > words_.length()) return false;
    const auto isWide = [](const Rasteriser::Point& one) { return one.x != (int16_t)one.x || one.y != (int16_t)one.y; };
    const auto isWideColor = [](const Rasteriser::Point& one) { return one.color != (uint16_t)one.color; };
    const bool wide = isWide(a) || isWide(b) || isWide(c) || (!isFlat && (isWideColor(a) || isWideColor(b) || isWideColor(c)));
    Writer to(&words_[used_]);
    to.put16((isFlat ? +FLAT : +SHADED) | (wide ? +IS_WIDE : 0) | (isGround ? +IS_GROUND : 0) | alpha << 8);
    for (const Rasteriser::Point* const corner : {&a, &b, &c}) {
        to.put(corner->x, wide);
        to.put(corner->y, wide);
    }
    if (isFlat) {
        to.put32(rgb);
    } else {
        for (const Rasteriser::Point* const corner : {&a, &b, &c}) to.put(corner->color, wide);
    }
    if (hasDepths) {
        for (const Rasteriser::Point* const corner : {&a, &b, &c}) to.put16(corner->depth);
        to.put16((int)(bias * 16));
    }
    used_ = (int)(to.at() - words_.data());
    return true;
}

bool TriangleList::add(const Triangle& triangle) {
    if (triangle.kind == FLAT || triangle.kind == SHADED) return addPlain(triangle.kind == FLAT, triangle.alpha, triangle.corners[0], triangle.corners[1], triangle.corners[2], triangle.rgb);
    if (used_ + LONGEST > words_.length()) return false;
    const bool isMark = triangle.kind == MARK;
    bool wide = false;
    for (int i = 0; i < (isMark ? 1 : 3); i++) {
        const Rasteriser::Point& corner = triangle.corners[i];
        wide |= corner.x != (int16_t)corner.x || corner.y != (int16_t)corner.y || (!isMark && corner.color != (uint16_t)corner.color);
    }
    Writer to(&words_[used_]);
    to.put16(triangle.kind | (wide ? +IS_WIDE : 0) | (isGround ? +IS_GROUND : 0) | triangle.alpha << 8);
    for (int i = 0; i < (isMark ? 1 : 3); i++) {
        to.put(triangle.corners[i].x, wide);
        to.put(triangle.corners[i].y, wide);
    }
    for (int i = 0; !isMark && i < 3; i++) to.put(triangle.corners[i].color, wide);
    if (hasTexture(triangle.kind)) {
        to.put16(triangle.texture);
        for (const Rasteriser::Place* const place : {&triangle.p, &triangle.m, &triangle.n}) {
            to.put32(place->x);
            to.put32(place->y);
            to.put32(place->z);
        }
    }
    if (hasDepths && !isMark) {
        for (const Rasteriser::Point& corner : triangle.corners) to.put16(corner.depth);
        to.put16((int)(bias * 16));
    }
    used_ = (int)(to.at() - words_.data());
    return true;
}

bool TriangleList::addModels(int end) {
    if (used_ + LONGEST > words_.length()) return false;
    words_[used_++] = MODELS;
    words_[used_++] = (uint16_t)end;
    return true;
}

bool TriangleList::addTextured(Triangle triangle, int id, const Texels& pixels) {
    // From the last on, as most are the same as before
    int index = (int)textures_.size() - 1;
    while (index >= 0 && (textures_[index].id != id || !textures_[index].pixels.isSame(pixels))) index--;
    if (index < 0 && textures_.size() == MOST_TEXTURES) return false;
    triangle.texture = index < 0 ? (int)textures_.size() : index;
    if (!add(triangle)) return false;
    if (index < 0) textures_.push_back({id, pixels});
    return true;
}

TriangleList::Triangle TriangleList::read(int& at) const {
    Reader from(&words_[at]);
    const int first = from.get16();
    Triangle triangle = {};
    triangle.kind = (Kind)(first & 7);
    triangle.alpha = first >> 8;
    triangle.isGround = (first & IS_GROUND) != 0;
    if (triangle.kind == MODELS) {
        triangle.rgb = from.get16();
        at = (int)(from.at() - words_.data());
        return triangle;
    }
    const bool wide = (first & IS_WIDE) != 0, isMark = triangle.kind == MARK, isFlat = triangle.kind == FLAT;
    for (int i = 0; i < (isMark ? 1 : 3); i++) {
        triangle.corners[i].x = from.getPlace(wide);
        triangle.corners[i].y = from.getPlace(wide);
    }
    if (isFlat) triangle.rgb = from.get32();
    for (int i = 0; !isFlat && !isMark && i < 3; i++) triangle.corners[i].color = from.getColor(wide);
    if (hasTexture(triangle.kind)) {
        triangle.texture = from.get16();
        for (Rasteriser::Place* const place : {&triangle.p, &triangle.m, &triangle.n}) {
            place->x = from.get32();
            place->y = from.get32();
            place->z = from.get32();
        }
    }
    if (hasDepths && !isMark) {
        for (Rasteriser::Point& corner : triangle.corners) corner.depth = from.get16();
        triangle.bias = (int16_t)from.get16();
    }
    at = (int)(from.at() - words_.data());
    return triangle;
}

void TriangleList::clear() {
    used_ = 0;
    textures_.clear();
}

} // namespace rt4
