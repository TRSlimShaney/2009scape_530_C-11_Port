#include "graphics/RidgedNoiseTexture.h"

#include "graphics/RidgedNoiseGenerator.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

RidgedNoiseTexture::RidgedNoiseTexture() : RidgedNoiseGenerator(8, 5, 8, 8, 2, 0.1f, 0.55f, 3.0f) {
}

JArray<int8_t> RidgedNoiseTexture::generateTexture() {
    textureData = JArray<int8_t>(524288);
    generate();
    return textureData;
}

void RidgedNoiseTexture::writeSample(int index, int8_t sample) {
    int offset = index * 2;
    int value = sample & 0xFF;
    int even = offset;
    int odd = offset + 1;
    textureData[even] = (int8_t)((value * 3) >> 5);
    textureData[odd] = (int8_t)(value >> 2);
}

} // namespace rt4
