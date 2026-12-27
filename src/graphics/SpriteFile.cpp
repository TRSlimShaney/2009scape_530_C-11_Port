#include "graphics/SpriteFile.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "graphics/GlIndexedSprite.h"
#include "graphics/GlRenderer.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

namespace {

typedef SpriteFile::Frame Frame;

Array<int> colors(const Frame& frame, const Array<int>& palette) {
    const Array<int> pixels(frame.pixels.length());
    for (int i = 0; i < pixels.length(); i++) pixels[i] = palette.at(frame.pixels[i] & 0xFF);
    return pixels;
}

Ref<SoftwareSprite> makeOpaque(const Frame& frame, const Array<int>& palette) {
    return makeRef<SoftwareSprite>(frame, colors(frame, palette));
}

Ref<SoftwareSprite> makeAlpha(const Frame& frame, const Array<int>& palette) {
    if (frame.opacities == nullptr) return makeOpaque(frame, palette);
    const Array<int> pixels = colors(frame, palette);
    for (int i = 0; i < pixels.length(); i++) pixels[i] |= (frame.opacities.at(i) & 0xFF) << 24;
    return makeRef<SoftwareAlphaSprite>(frame, pixels);
}

Ref<Sprite> makeSprite(const Frame& frame, const Array<int>& palette) { return Sprite::forRenderer(makeOpaque(frame, palette)); }
Ref<Sprite> makeAlphaSprite(const Frame& frame, const Array<int>& palette) { return Sprite::forRenderer(makeAlpha(frame, palette)); }

Ref<SoftwareIndexedSprite> makeSoftwareIndexed(const Frame& frame, const Array<int>& palette) {
    return makeRef<SoftwareIndexedSprite>(frame, frame.pixels, palette);
}

Ref<IndexedSprite> makeIndexed(const Frame& frame, const Array<int>& palette) {
    if (theClient().gl.enabled) return makeRef<GlIndexedSprite>(frame, frame.pixels, palette);
    return makeSoftwareIndexed(frame, palette);
}

template <typename T>
Ref<T> first(const SpriteFile& file, Ref<T> (*make)(const Frame&, const Array<int>&)) {
    return file.isLoaded() ? make(file.frames[0], file.palette) : Ref<T>();
}

template <typename T>
UniqueArray<Ref<T>> all(const SpriteFile& file, Ref<T> (*make)(const Frame&, const Array<int>&)) {
    if (!file.isLoaded()) return {};
    UniqueArray<Ref<T>> made((int)file.frames.size());
    for (int i = 0; i < made.length(); i++) made[i] = make(file.frames[i], file.palette);
    return made;
}

} // namespace

SpriteFile::SpriteFile(Js5& js5, int group) { decode(js5.fetchFile(group, 0)); }

SpriteFile SpriteFile::byId(Js5& js5, int id) {
    SpriteFile file;
    file.decode(js5.fetchFile(id));
    return file;
}

Ref<Sprite> SpriteFile::sprite() const { return first(*this, makeSprite); }
UniqueArray<Ref<Sprite>> SpriteFile::sprites() const { return all(*this, makeSprite); }
UniqueArray<Ref<Sprite>> SpriteFile::alphaSprites() const { return all(*this, makeAlphaSprite); }
Ref<IndexedSprite> SpriteFile::indexedSprite() const { return first(*this, makeIndexed); }
UniqueArray<Ref<IndexedSprite>> SpriteFile::indexedSprites() const { return all(*this, makeIndexed); }
Ref<SoftwareSprite> SpriteFile::softwareSprite() const { return first(*this, makeOpaque); }
UniqueArray<Ref<SoftwareSprite>> SpriteFile::softwareSprites() const { return all(*this, makeOpaque); }
Ref<SoftwareSprite> SpriteFile::softwareAlphaSprite() const { return first(*this, makeAlpha); }
Ref<SoftwareIndexedSprite> SpriteFile::softwareIndexedSprite() const { return first(*this, makeSoftwareIndexed); }
UniqueArray<Ref<SoftwareIndexedSprite>> SpriteFile::softwareIndexedSprites() const { return all(*this, makeSoftwareIndexed); }

// The pixels come first, and what is needed to read them is at the end.
void SpriteFile::decode(const Array<int8_t>& data) {
    if (data == nullptr) return;
    Buffer buffer(data);
    buffer.offset = data.length() - 2;
    frames.resize(buffer.g2());
    const int sizes = data.length() - 7 - (int)frames.size() * 8;
    buffer.offset = sizes;
    const int innerWidth = buffer.g2(), innerHeight = buffer.g2();
    const int colorCount = buffer.g1() + 1;
    for (Frame& frame : frames) {
        frame.innerWidth = innerWidth;
        frame.innerHeight = innerHeight;
    }
    for (int SpriteSize::*field : {&SpriteSize::xOffset, &SpriteSize::yOffset, &SpriteSize::width, &SpriteSize::height})
        for (Frame& frame : frames) frame.*field = buffer.g2();

    buffer.offset = sizes - (colorCount - 1) * 3;
    palette = Array<int>(colorCount);
    for (int i = 1; i < colorCount; i++) {
        palette.at(i) = buffer.g3();
        if (palette.at(i) == 0) palette.at(i) = 1;  // black, since 0 is nothing
    }

    enum { BY_COLUMN = 0x1, HAS_OPACITIES = 0x2 };
    buffer.offset = 0;
    for (Frame& frame : frames) {
        const int flags = buffer.g1();
        const auto read = [&](const Array<int8_t>& values) {
            if ((flags & BY_COLUMN) == 0) {
                for (int8_t& value : values) value = buffer.g1b();
            } else {
                for (int x = 0; x < frame.width; x++)
                    for (int y = 0; y < frame.height; y++) values[x + y * frame.width] = buffer.g1b();
            }
        };
        if ((int64_t)frame.width * frame.height > data.length() - buffer.offset) throw Error("Bad size of a sprite");
        frame.pixels = Array<int8_t>(frame.width * frame.height);
        read(frame.pixels);
        if ((flags & HAS_OPACITIES) == 0) continue;
        const Array<int8_t> opacities(frame.width * frame.height);
        read(opacities);
        for (int8_t opacity : opacities)
            if (opacity != -1) frame.opacities = opacities;
    }
}

} // namespace rt4
