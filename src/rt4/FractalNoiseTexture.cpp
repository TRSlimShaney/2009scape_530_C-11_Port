#include "rt4/FractalNoiseTexture.h"

#include "rt4/FractalNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

FractalNoiseTexture::FractalNoiseTexture() : FractalNoiseGenerator(12, 5, 16, 2, 2, 0.45f) {
}

FractalNoiseTexture::~FractalNoiseTexture() {
}

void FractalNoiseTexture::writeSample(int index, int8_t sample) {
    int offset = index * 2;
    int8_t value = (int8_t)(((sample >> 1) & 0x7F) + 127);
    int even = offset;
    int odd = offset + 1;
    textureData[even] = value;
    textureData[odd] = value;
}

jvm::JArray<int8_t> FractalNoiseTexture::generateTexture() {
    textureData = jvm::JArray<int8_t>(524288);
    generate();
    return textureData;
}

} // namespace rt4
