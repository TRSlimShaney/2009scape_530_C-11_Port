#include "graphics/FractalNoiseGenerator.h"

#include <cstdlib>

#include <cmath>

#include "graphics/PerlinNoiseGenerator.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

FractalNoiseGenerator::FractalNoiseGenerator(int seed, int width, int height, int octaves, int amplitude, float persistence) : PerlinNoiseGenerator(seed, width, height, octaves, amplitude) {
    octaveWeights = Array<int>(octaveCount);
    for (int i = 0; i < octaveCount; i++) {
        octaveWeights[i] = (int)(int16_t)truncToInt(std::pow((double)persistence, (double)i) * 4096.0);
    }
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
    accumulator = std::abs(accumulator);
    if (accumulator >= 4096) {
        accumulator = 4095;
    }
    writeSample(writePos++, (int8_t)(accumulator >> 4));
    accumulator = 0;
}

} // namespace rt4
