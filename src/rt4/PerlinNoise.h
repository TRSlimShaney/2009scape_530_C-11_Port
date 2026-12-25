#ifndef RT4_PERLINNOISE_H
#define RT4_PERLINNOISE_H

#include "jvm/jvm.h"

namespace rt4 {

class PerlinNoise : public jvm::JObject {
public:
    PerlinNoise();
    virtual ~PerlinNoise();

    static int getTileHeight(int x, int y);
    static int interpolatedNoise(int frequency, int x, int y);
    static int smoothNoise(int x, int y);
    static int interpolate(int a, int b, int t, int scale);
    static int noise(int x, int y);
};

} // namespace rt4

#endif
