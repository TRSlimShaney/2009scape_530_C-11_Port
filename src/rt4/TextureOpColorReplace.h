#ifndef RT4_TEXTUREOPCOLORREPLACE_H
#define RT4_TEXTUREOPCOLORREPLACE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpColorReplace : public TextureOp {
public:
    int greenMultiplier = 4096;
    int blueMultiplier = 4096;
    int redMultiplier = 4096;
    int tolerance = 409;
    jvm::JArray<int> targetColor;

    TextureOpColorReplace();
    virtual ~TextureOpColorReplace();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
