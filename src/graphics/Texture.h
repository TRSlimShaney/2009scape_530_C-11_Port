#ifndef RT4_TEXTURE_H
#define RT4_TEXTURE_H

#include <cstdint>
#include <memory>
#include <vector>

#include "core/IntUtils.h"
#include "core/Arithmetic.h"
#include "core/Array.h"

namespace rt4 {

class Buffer;
class TextureOp;
class Textures;

// How bright the channels of a texture come out
class TextureBrightness {
public:
    void set(double brightness);
    int of(int channel) const { return map_[ints::clamp(channel >> 4, 0, 255)]; }

private:
    double inUse_ = -1.0;
    int map_[256] = {};
};

// A texture as the game's data has it: the operations (graphics/ops) that draw it, in any size.
class Texture {
public:
    explicit Texture(Buffer& data);
    ~Texture();

    // Whether the sprites and other textures it is made from are there
    bool isReady(Textures& textures) const;

    // Square pictures; brightness is an exponent, 1 for none. textures may be null for one made without others.
    Array<int> drawArgb(int size, bool transposed, bool mirrored, double brightness, Textures* textures) const;
    Array<int8_t> drawRgba(int size, bool transposed, double brightness, Textures* textures) const;  // mirrored

private:
    TextureOp* operationAt(int index) const;  // throws if there is none
    void checkInputs() const;

    template <typename SetPixel>
    void draw(int size, bool transposed, bool mirrored, double brightness, Textures* textures, SetPixel setPixel) const;

    std::vector<std::unique_ptr<TextureOp>> operations_;
    TextureOp* color_;
    TextureOp* alpha_;
};

} // namespace rt4

#endif
