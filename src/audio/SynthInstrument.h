#ifndef RT4_SYNTHINSTRUMENT_H
#define RT4_SYNTHINSTRUMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SynthEnvelope;
class SynthFilter;

class SynthInstrument : public Object {
public:
    static Array<int> samples;  // initializer not ported
    static Array<int> oscillatorIntervalRanges;
    static Array<int> oscillatorMinIntervals;
    static Array<int> oscillatorTimes;
    static Array<int> oscillatorStartSamples;
    static Array<int> scaledOscillatorAmplitudes;
    static Array<int> NOISE;
    static Array<int> SINE;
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
    Array<int> harmonicVolume;
    Array<int> harmonicDelay;
    int reverbVolume = 100;
    Array<int> harmonicSemitone;

    SynthInstrument();
    virtual ~SynthInstrument();

    int evaluateWaveform(int phase, int amplitude, int waveform);
    Array<int> getSamples(int sampleCount, int duration);
    void decode(Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
