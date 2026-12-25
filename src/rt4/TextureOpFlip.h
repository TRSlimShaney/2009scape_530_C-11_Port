#ifndef RT4_TEXTUREOPFLIP_H
#define RT4_TEXTUREOPFLIP_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpFlip : public TextureOp {
public:
    bool flipHorizontal = true;
    bool flipVertical = true;

    TextureOpFlip();
    virtual ~TextureOpFlip();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
