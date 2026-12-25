#ifndef RT4_TEXTUREOPBUMPMAP_H
#define RT4_TEXTUREOPBUMPMAP_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class Buffer;

class TextureOpBumpMap : public TextureOp {
public:
    JArray<int> lightDirection;
    int lightAzimuth = 3216;
    int bumpStrength = 4096;
    int lightElevation = 3216;

    TextureOpBumpMap();
    virtual ~TextureOpBumpMap();

    virtual void decode(int opcode, Ref<Buffer> buf) override;
    virtual void postDecode() override;
    virtual JArray<int> getMonochromeOutput(int row) override;
    void computeDirectionVector();
};

} // namespace rt4

#endif
