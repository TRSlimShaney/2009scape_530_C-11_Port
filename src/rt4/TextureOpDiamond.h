#ifndef RT4_TEXTUREOPDIAMOND_H
#define RT4_TEXTUREOPDIAMOND_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpDiamond : public TextureOp {
public:
    int borderWidth = 585;

    TextureOpDiamond();
    virtual ~TextureOpDiamond();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
};

} // namespace rt4

#endif
