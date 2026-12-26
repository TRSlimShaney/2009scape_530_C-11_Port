#ifndef RT4_TEXTURE_H
#define RT4_TEXTURE_H

#include <memory>
#include <vector>

#include "core/Array.h"
#include "core/Object.h"

namespace rt4 {

class Buffer;
class Js5;
class TextureOp;
class TextureProvider;

// A texture as the game's data has it: the operations (graphics/ops) that draw it, in any size.
class Texture : public Object {
public:
    explicit Texture(Buffer& data);
    ~Texture() override;

    // Whether the sprites and other textures it is made from are there
    bool isReady(const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const;

    // Square pictures; brightness is an exponent, 1 for none.
    Array<int> drawArgb(int size, bool transposed, bool mirrored, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const;
    Array<int8_t> drawRgba(int size, bool transposed, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites) const;  // mirrored

private:
    template <typename SetPixel>
    void draw(int size, bool transposed, bool mirrored, double brightness, const Ref<TextureProvider>& textures, const Ref<Js5>& sprites, SetPixel setPixel) const;

    std::vector<std::unique_ptr<TextureOp>> operations_;
    TextureOp* color_;
    TextureOp* alpha_;
};

} // namespace rt4

#endif
