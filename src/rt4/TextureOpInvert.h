#ifndef RT4_TEXTUREOPINVERT_H
#define RT4_TEXTUREOPINVERT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpInvert : public TextureOp {
public:
    TextureOpInvert();
    virtual ~TextureOpInvert();

    virtual JArray<int> getMonochromeOutput(int row) override;
    virtual void decode(int opcode, Ref<Buffer> buffer) override;
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
