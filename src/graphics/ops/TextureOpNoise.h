#ifndef RT4_TEXTUREOPNOISE_H
#define RT4_TEXTUREOPNOISE_H

#include "jvm/jvm.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

class TextureOpNoise : public TextureOp {
public:
    TextureOpNoise();

    int hashNoise(int x, int y);
    virtual JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
