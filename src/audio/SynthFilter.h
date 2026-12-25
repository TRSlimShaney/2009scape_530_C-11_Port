#ifndef RT4_SYNTHFILTER_H
#define RT4_SYNTHFILTER_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;

class SynthFilter : public Object {
public:
    static Array<Array<int>> coefficients;
    static Array<Array<float>> floatingCoefficients;
    static float floatingInverseA0;
    static int inverseA0;
    Array<int> pairs;
    Array<Array<Array<int>>> gain;
    Array<Array<Array<int>>> octaves;
    Array<int> inverseGain;

    SynthFilter();

    static float getOctavePhase(float pitch);
    void decode(Ref<Buffer> buf, Ref<SynthEnvelope> envelope);
    int compute(int channel, float t);
    float getAmplitude(int channel, int pair, float t);
    float getInterpolatedPhase(int channel, int pair, float t);
};

} // namespace rt4

#endif
