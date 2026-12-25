#ifndef RT4_PCMRESAMPLER_H
#define RT4_PCMRESAMPLER_H

#include "jvm/jvm.h"

namespace rt4 {

class PcmResampler : public jvm::JObject {
public:
    int outputRate{};
    jvm::JArray<jvm::JArray<int> > filterCoefficients;
    int inputRate{};

    PcmResampler(int srcRate, int destRate);
    virtual ~PcmResampler();

    static int gcd(int a, int b);
    jvm::JArray<int8_t> resample(jvm::JArray<int8_t> samples);
    int scaleRate(int rate);
    int scalePosition(int position);
};

} // namespace rt4

#endif
