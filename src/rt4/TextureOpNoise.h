#ifndef RT4_TEXTUREOPNOISE_H
#define RT4_TEXTUREOPNOISE_H

#include "jvm/jvm.h"
#include "rt4/TextureOp.h"

namespace rt4 {

class TextureOpNoise : public TextureOp {
public:
    TextureOpNoise();
    virtual ~TextureOpNoise();

    int hashNoise(int x, int y);
    virtual jvm::JArray<int> getMonochromeOutput(int row) override;
};

} // namespace rt4

#endif
