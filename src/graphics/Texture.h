#ifndef RT4_TEXTURE_H
#define RT4_TEXTURE_H

#include <cstdint>
#include <memory>
#include <vector>

#include "core/Array.h"

namespace rt4 {

class Buffer;
class TextureOp;
class Textures;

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

// How bright textures are drawn, as the last one was
class TextureBrightness {
public:
    TextureBrightness();
    ~TextureBrightness();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
