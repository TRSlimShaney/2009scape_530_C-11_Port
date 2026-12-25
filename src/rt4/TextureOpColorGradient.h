#ifndef RT4_TEXTUREOPCOLORGRADIENT_H
#define RT4_TEXTUREOPCOLORGRADIENT_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpColorGradient : public TextureOp {
public:
    JArray<JArray<int>> samples;
    JArray<int> colors;

    TextureOpColorGradient();
    virtual ~TextureOpColorGradient();

    virtual void postDecode() override;
    void setPreset(int preset);
    virtual void decode(int opcode, Ref<Buffer> buf) override;
    void interpolate();
    virtual JArray<JArray<int>> getColorOutput(int row) override;
};

} // namespace rt4

#endif
