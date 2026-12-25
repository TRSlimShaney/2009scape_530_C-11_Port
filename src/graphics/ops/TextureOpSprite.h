#ifndef RT4_TEXTUREOPSPRITE_H
#define RT4_TEXTUREOPSPRITE_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpSprite : public TextureOp {
public:
    int width{};
    int height{};
    JArray<int> pixels;
    int spriteId = -1;

    TextureOpSprite();

    bool loadSprite();
    virtual int getRequiredSpriteId() override;
    virtual JArray<JArray<int>> getColorOutput(int row) override;
    virtual void decode(int opcode, Ref<Buffer> buffer) override;
    virtual void clearImageCache() override;
};

} // namespace rt4

#endif
