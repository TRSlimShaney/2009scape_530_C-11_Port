#ifndef RT4_PERLINNOISEGENERATOR_H
#define RT4_PERLINNOISEGENERATOR_H

#include "jvm/jvm.h"

namespace rt4 {

class PerlinNoiseGenerator : public jvm::JObject {  // Java abstract class
public:
    jvm::JArray<int16_t> amplitudes;
    jvm::JArray<int16_t> permutations;
    int seed = 0;
    int scaleX = 4;
    int scaleY = 4;
    int scaleZ = 4;
    int octaveCount = 4;

    PerlinNoiseGenerator(int seed, int octaveCount, int scaleX, int scaleY, int scaleZ);
    virtual ~PerlinNoiseGenerator();

    static int gradient(int x, int y, int z, int hash);
    void generate();
    virtual void finishSample() = 0;
    void initAmplitudes();
    virtual void resetState() = 0;
    void initPermutations();
    virtual void accumulate(int value, int octave) = 0;
};

} // namespace rt4

#endif
