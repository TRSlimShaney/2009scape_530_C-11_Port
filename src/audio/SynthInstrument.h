#ifndef RT4_SYNTHINSTRUMENT_H
#define RT4_SYNTHINSTRUMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;
class SynthFilter;

class SynthInstrument : public jvm::JObject {
public:
    static JArray<int> samples;  // initializer not ported
    static JArray<int> oscillatorIntervalRanges;
    static JArray<int> oscillatorMinIntervals;
    static JArray<int> oscillatorTimes;
    static JArray<int> oscillatorStartSamples;
    static JArray<int> scaledOscillatorAmplitudes;
    static JArray<int> NOISE;
    static JArray<int> SINE;
    Ref<SynthEnvelope> amplitudeModulationAmplitudeEnvelope;
    Ref<SynthEnvelope> gateClosedPhaseEnvelope;
    Ref<SynthEnvelope> amplitudeEnvelope;
    Ref<SynthEnvelope> gateOpenPhaseEnvelope;
    Ref<SynthEnvelope> phaseEnvelope;
    Ref<SynthEnvelope> filterEnvelope;
    Ref<SynthEnvelope> amplitudeModulationEnvelope;
    Ref<SynthFilter> filter;
    Ref<SynthEnvelope> phaseModulationAmplitudeEnvelope;
    Ref<SynthEnvelope> phaseModulationEnvelope;
    int length = 500;
    int reverbDelay = 0;
    int start = 0;
    JArray<int> harmonicVolume;
    JArray<int> harmonicDelay;
    int reverbVolume = 100;
    JArray<int> harmonicSemitone;

    SynthInstrument();
    virtual ~SynthInstrument();

    int evaluateWaveform(int phase, int amplitude, int waveform);
    JArray<int> getSamples(int sampleCount, int duration);
    void decode(Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
