#ifndef RT4_PCMRESAMPLER_H
#define RT4_PCMRESAMPLER_H

#include "jvm/jvm.h"

namespace rt4 {

class PcmResampler : public Object {
public:
    int outputRate{};
    Array<Array<int>> filterCoefficients;
    int inputRate{};

    PcmResampler(int srcRate, int destRate);

    static int gcd(int a, int b);
    Array<int8_t> resample(Array<int8_t> samples);
    int scaleRate(int rate);
    int scalePosition(int position);
};

} // namespace rt4

#endif
