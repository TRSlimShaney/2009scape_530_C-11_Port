#ifndef RT4_FRACTALNOISETEXTURE_H
#define RT4_FRACTALNOISETEXTURE_H

#include "jvm/jvm.h"
#include "graphics/FractalNoiseGenerator.h"

namespace rt4 {

class FractalNoiseTexture : public FractalNoiseGenerator {
public:
    JArray<int8_t> textureData;

    FractalNoiseTexture();

    virtual void writeSample(int index, int8_t sample) override;
    JArray<int8_t> generateTexture();
};

} // namespace rt4

#endif
