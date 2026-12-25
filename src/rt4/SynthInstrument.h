#ifndef RT4_SYNTHINSTRUMENT_H
#define RT4_SYNTHINSTRUMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;
class SynthFilter;

class SynthInstrument : public jvm::JObject {
public:
    static jvm::JArray<int> samples;  // initializer not ported
    static jvm::JArray<int> oscillatorIntervalRanges;
    static jvm::JArray<int> oscillatorMinIntervals;
    static jvm::JArray<int> oscillatorTimes;
    static jvm::JArray<int> oscillatorStartSamples;
    static jvm::JArray<int> scaledOscillatorAmplitudes;
    static jvm::JArray<int> NOISE;
    static jvm::JArray<int> SINE;
    jvm::Ref<SynthEnvelope> amplitudeModulationAmplitudeEnvelope;
    jvm::Ref<SynthEnvelope> gateClosedPhaseEnvelope;
    jvm::Ref<SynthEnvelope> amplitudeEnvelope;
    jvm::Ref<SynthEnvelope> gateOpenPhaseEnvelope;
    jvm::Ref<SynthEnvelope> phaseEnvelope;
    jvm::Ref<SynthEnvelope> filterEnvelope;
    jvm::Ref<SynthEnvelope> amplitudeModulationEnvelope;
    jvm::Ref<SynthFilter> filter;
    jvm::Ref<SynthEnvelope> phaseModulationAmplitudeEnvelope;
    jvm::Ref<SynthEnvelope> phaseModulationEnvelope;
    int length = 500;
    int reverbDelay = 0;
    int start = 0;
    jvm::JArray<int> harmonicVolume;
    jvm::JArray<int> harmonicDelay;
    int reverbVolume = 100;
    jvm::JArray<int> harmonicSemitone;

    SynthInstrument();
    virtual ~SynthInstrument();

    int evaluateWaveform(int phase, int amplitude, int waveform);
    jvm::JArray<int> getSamples(int sampleCount, int duration);
    void decode(jvm::Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
