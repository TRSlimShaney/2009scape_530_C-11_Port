#ifndef RT4_RIDGEDNOISEGENERATOR_H
#define RT4_RIDGEDNOISEGENERATOR_H

#include "jvm/jvm.h"
#include "rt4/PerlinNoiseGenerator.h"

namespace rt4 {

class RidgedNoiseGenerator : public PerlinNoiseGenerator {
public:
    int weight{};
    int signal_{};
    jvm::JArray<int8_t> output;
    int writePos{};
    int accumulator{};
    int decay{};
    int threshold{};
    int initialWeight{};
    int currentWeight{};

    RidgedNoiseGenerator(int seed, int octaves, int freqX, int freqY, int freqZ, float gain, float threshold, float decay);
    virtual ~RidgedNoiseGenerator();

    virtual void writeSample(int index, int8_t value);
    virtual void finishSample() override;
    virtual void accumulate(int noise, int octave) override;
    virtual void resetState() override;
};

} // namespace rt4

#endif
