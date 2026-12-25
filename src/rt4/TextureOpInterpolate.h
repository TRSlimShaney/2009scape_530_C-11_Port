#ifndef RT4_TEXTUREOPINTERPOLATE_H
#define RT4_TEXTUREOPINTERPOLATE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpInterpolate : public TextureOp {
public:
    TextureOpInterpolate();
    virtual ~TextureOpInterpolate();

    virtual JArray<JArray<int>> getColorOutput(int row) override;
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
