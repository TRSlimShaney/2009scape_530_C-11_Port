#ifndef RT4_TEXTUREOPBINARY_H
#define RT4_TEXTUREOPBINARY_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBinary : public TextureOp {
public:
    int maxValue = 4096;
    int minValue = 0;

    TextureOpBinary();
    virtual ~TextureOpBinary();

    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
};

} // namespace rt4

#endif
