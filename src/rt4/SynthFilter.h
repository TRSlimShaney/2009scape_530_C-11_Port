#ifndef RT4_SYNTHFILTER_H
#define RT4_SYNTHFILTER_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;

class SynthFilter : public jvm::JObject {
public:
    static jvm::JArray<jvm::JArray<int> > coefficients;
    static jvm::JArray<jvm::JArray<float> > floatingCoefficients;
    static float floatingInverseA0;
    static int inverseA0;
    jvm::JArray<int> pairs;
    jvm::JArray<jvm::JArray<jvm::JArray<int> > > gain;
    jvm::JArray<jvm::JArray<jvm::JArray<int> > > octaves;
    jvm::JArray<int> inverseGain;

    SynthFilter();
    virtual ~SynthFilter();

    static float getOctavePhase(float pitch);
    void decode(jvm::Ref<Buffer> buf, jvm::Ref<SynthEnvelope> envelope);
    int compute(int channel, float t);
    float getAmplitude(int channel, int pair, float t);
    float getInterpolatedPhase(int channel, int pair, float t);

    static void clinit();
};

} // namespace rt4

#endif
