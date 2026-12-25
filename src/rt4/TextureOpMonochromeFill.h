#ifndef RT4_TEXTUREOPMONOCHROMEFILL_H
#define RT4_TEXTUREOPMONOCHROMEFILL_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpMonochromeFill : public TextureOp {
public:
    int fillValue{};

    explicit TextureOpMonochromeFill(int value);
    TextureOpMonochromeFill();
    virtual ~TextureOpMonochromeFill();

    virtual void decode(int opcode, Ref<Buffer> buffer) override;
    virtual JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
