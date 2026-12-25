#include "rt4/FractalNoiseGenerator.h"

#include <cmath>

#include "rt4/PerlinNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

FractalNoiseGenerator::FractalNoiseGenerator(int seed, int width, int height, int octaves, int amplitude, float persistence) : PerlinNoiseGenerator(seed, width, height, octaves, amplitude) {
    octaveWeights = jvm::JArray<int>(octaveCount);
    for (int i = 0; i < octaveCount; i++) {
        octaveWeights[i] = (int)(int16_t)jvm::d2i((std::pow((double)persistence, (double)i) * 4096.0));
    }
}

FractalNoiseGenerator::~FractalNoiseGenerator() {
}

void FractalNoiseGenerator::accumulate(int sample, int octave) {
    accumulator += (sample * octaveWeights[octave]) >> 12;
}

void FractalNoiseGenerator::resetState() {
    writePos = 0;
    accumulator = 0;
}

void FractalNoiseGenerator::writeSample(int index, int8_t value) {
    output[writePos++] = (int8_t)(((value >> 1) & 0x7F) + 127);
}

void FractalNoiseGenerator::finishSample() {
    accumulator = jvm::iabs(accumulator);
    if (accumulator >= 4096) {
        accumulator = 4095;
    }
    writeSample(writePos++, (int8_t)(accumulator >> 4));
    accumulator = 0;
}

} // namespace rt4
