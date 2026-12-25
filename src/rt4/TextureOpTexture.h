#ifndef RT4_TEXTUREOPTEXTURE_H
#define RT4_TEXTUREOPTEXTURE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpTexture : public TextureOp {
public:
    JArray<int> pixels;
    int width{};
    int height{};
    int textureId = -1;

    TextureOpTexture();
    virtual ~TextureOpTexture();

    virtual JArray<JArray<int>> getColorOutput(int row) override;
    bool loadTexture();
    virtual void decode(int opcode, Ref<Buffer> buffer) override;
    virtual void clearImageCache() override;
    virtual int getRequiredTextureId() override;
};

} // namespace rt4

#endif
