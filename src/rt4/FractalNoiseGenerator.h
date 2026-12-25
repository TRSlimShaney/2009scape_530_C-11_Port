#ifndef RT4_FRACTALNOISEGENERATOR_H
#define RT4_FRACTALNOISEGENERATOR_H

#include "jvm/jvm.h"
#include "rt4/PerlinNoiseGenerator.h"

namespace rt4 {

class FractalNoiseGenerator : public PerlinNoiseGenerator {
public:
    int accumulator{};
    jvm::JArray<int8_t> output;
    int writePos{};
    jvm::JArray<int> octaveWeights;  // initializer not ported

    FractalNoiseGenerator(int seed, int width, int height, int octaves, int amplitude, float persistence);
    virtual ~FractalNoiseGenerator();

    virtual void accumulate(int sample, int octave) override;
    virtual void resetState() override;
    virtual void writeSample(int index, int8_t value);
    virtual void finishSample() override;
};

} // namespace rt4

#endif
