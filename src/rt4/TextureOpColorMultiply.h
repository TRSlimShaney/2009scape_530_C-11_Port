#ifndef RT4_TEXTUREOPCOLORMULTIPLY_H
#define RT4_TEXTUREOPCOLORMULTIPLY_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpColorMultiply : public TextureOp {
public:
    int greenMultiplier = 4096;
    int redMultiplier = 4096;
    int blueMultiplier = 4096;

    TextureOpColorMultiply();
    virtual ~TextureOpColorMultiply();

    virtual void decode(int opcode, Ref<Buffer> buffer) override;
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
