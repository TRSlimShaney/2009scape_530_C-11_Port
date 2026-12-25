#ifndef RT4_TEXTUREOPCOLORFILL_H
#define RT4_TEXTUREOPCOLORFILL_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpColorFill : public TextureOp {
public:
    int red{};
    int green{};
    int blue{};

    explicit TextureOpColorFill(int color);
    TextureOpColorFill();
    virtual ~TextureOpColorFill();

    void setColor(int color);
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
    virtual void decode(int opcode, jvm::Ref<Buffer> buffer) override;
};

} // namespace rt4

#endif
