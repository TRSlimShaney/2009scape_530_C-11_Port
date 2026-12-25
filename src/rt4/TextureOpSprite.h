#ifndef RT4_TEXTUREOPSPRITE_H
#define RT4_TEXTUREOPSPRITE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpSprite : public TextureOp {
public:
    int width{};
    int height{};
    jvm::JArray<int> pixels;
    int spriteId = -1;

    TextureOpSprite();
    virtual ~TextureOpSprite();

    bool loadSprite();
    virtual int getRequiredSpriteId() override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
    virtual void clearImageCache() override;
};

} // namespace rt4

#endif
