#ifndef RT4_TEXTUREOPCOLORGRADIENT_H
#define RT4_TEXTUREOPCOLORGRADIENT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpColorGradient : public TextureOp {
public:
    jvm::JArray<jvm::JArray<int> > samples;
    jvm::JArray<int> colors;

    TextureOpColorGradient();
    virtual ~TextureOpColorGradient();

    virtual void postDecode() override;
    void setPreset(int preset);
    virtual void decode(int opcode, jvm::Ref<Buffer> buf) override;
    void interpolate();
    virtual jvm::JArray<jvm::JArray<int> > getColorOutput(int row) override;
};

} // namespace rt4

#endif
