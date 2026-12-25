#include "rt4/RidgedNoiseGenerator.h"

#include <cmath>

#include "rt4/PerlinNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

RidgedNoiseGenerator::RidgedNoiseGenerator(int seed, int octaves, int freqX, int freqY, int freqZ, float gain, float threshold, float decay) : PerlinNoiseGenerator(seed, octaves, freqX, freqY, freqZ) {
    this->decay = jvm::f2i((decay * 4096.0f));
    this->threshold = jvm::f2i((threshold * 4096.0f));
    currentWeight = initialWeight = jvm::d2i((std::pow(0.5, (double)(-gain)) * 4096.0));
}

RidgedNoiseGenerator::~RidgedNoiseGenerator() {
}

void RidgedNoiseGenerator::writeSample(int index, int8_t value) {
    output[index] = value;
}

void RidgedNoiseGenerator::finishSample() {
    currentWeight = initialWeight;
    accumulator >>= 4;
    if (accumulator < 0) {
        accumulator = 0;
    } else if (accumulator > 255) {
        accumulator = 255;
    }
    writeSample(writePos++, (int8_t)accumulator);
    accumulator = 0;
}

void RidgedNoiseGenerator::accumulate(int noise, int octave) {
    if (octave == 0) {
        weight = 4096;
        signal_ = threshold - (noise >= 0 ? noise : -noise);
        signal_ = (signal_ * signal_) >> 12;
        accumulator = signal_;
        return;
    }
    weight = (decay * signal_) >> 12;
    if (weight < 0) {
        weight = 0;
    } else if (weight > 4096) {
        weight = 4096;
    }
    signal_ = threshold - (noise >= 0 ? noise : -noise);
    signal_ = (signal_ * signal_) >> 12;
    signal_ = (signal_ * weight) >> 12;
    accumulator += (currentWeight * signal_) >> 12;
    currentWeight = (initialWeight * currentWeight) >> 12;
}

void RidgedNoiseGenerator::resetState() {
    writePos = 0;
    accumulator = 0;
}

} // namespace rt4
