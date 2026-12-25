#ifndef RT4_TEXTUREOPNORMALMAP_H
#define RT4_TEXTUREOPNORMALMAP_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpNormalMap : public TextureOp {
public:
    int strength = 4096;
    bool biased = true;

    TextureOpNormalMap();
    virtual ~TextureOpNormalMap();

    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
