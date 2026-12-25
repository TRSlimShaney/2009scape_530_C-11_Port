#ifndef RT4_TEXTUREOPRANGE_H
#define RT4_TEXTUREOPRANGE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpRange : public TextureOp {
public:
    int rangeMin = 1024;
    int rangeSpan = 2048;
    int rangeMax = 3072;

    TextureOpRange();
    virtual ~TextureOpRange();

    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual void postDecode() override;
};

} // namespace rt4

#endif
