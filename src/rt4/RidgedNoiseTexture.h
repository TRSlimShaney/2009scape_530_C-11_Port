#ifndef RT4_RIDGEDNOISETEXTURE_H
#define RT4_RIDGEDNOISETEXTURE_H

#include "jvm/jvm.h"
#include "rt4/RidgedNoiseGenerator.h"

namespace rt4 {

class RidgedNoiseTexture : public RidgedNoiseGenerator {
public:
    jvm::JArray<int8_t> textureData;

    RidgedNoiseTexture();
    virtual ~RidgedNoiseTexture();

    jvm::JArray<int8_t> generateTexture();
    virtual void writeSample(int index, int8_t sample) override;
};

} // namespace rt4

#endif
