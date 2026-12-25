#ifndef RT4_SYNTHFILTER_H
#define RT4_SYNTHFILTER_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;

class SynthFilter : public jvm::JObject {
public:
    static JArray<JArray<int>> coefficients;
    static JArray<JArray<float>> floatingCoefficients;
    static float floatingInverseA0;
    static int inverseA0;
    JArray<int> pairs;
    JArray<JArray<JArray<int>>> gain;
    JArray<JArray<JArray<int>>> octaves;
    JArray<int> inverseGain;

    SynthFilter();
    virtual ~SynthFilter();

    static float getOctavePhase(float pitch);
    void decode(Ref<Buffer> buf, Ref<SynthEnvelope> envelope);
    int compute(int channel, float t);
    float getAmplitude(int channel, int pair, float t);
    float getInterpolatedPhase(int channel, int pair, float t);

    static void clinit();
};

} // namespace rt4

#endif
