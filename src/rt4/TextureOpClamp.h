#ifndef RT4_TEXTUREOPCLAMP_H
#define RT4_TEXTUREOPCLAMP_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpClamp : public TextureOp {
public:
    int lowerBound = 0;
    int upperBound = 4096;

    TextureOpClamp();
    virtual ~TextureOpClamp();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
