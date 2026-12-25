#include "rt4/SynthInstrument.h"

#include <cmath>

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/SynthEnvelope.h"
#include "rt4/SynthFilter.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> SynthInstrument::samples;
jvm::JArray<int> SynthInstrument::oscillatorIntervalRanges;
jvm::JArray<int> SynthInstrument::oscillatorMinIntervals;
jvm::JArray<int> SynthInstrument::oscillatorTimes;
jvm::JArray<int> SynthInstrument::oscillatorStartSamples;
jvm::JArray<int> SynthInstrument::scaledOscillatorAmplitudes;
jvm::JArray<int> SynthInstrument::NOISE;
jvm::JArray<int> SynthInstrument::SINE;

SynthInstrument::SynthInstrument() {
    harmonicVolume = jvm::JArray<int>{0, 0, 0, 0, 0};
    harmonicDelay = jvm::JArray<int>{0, 0, 0, 0, 0};
    harmonicSemitone = jvm::JArray<int>{0, 0, 0, 0, 0};
}

SynthInstrument::~SynthInstrument() {
}

int SynthInstrument::evaluateWaveform(int phase, int amplitude, int waveform) {
    if (waveform == 1) {
        return (phase & 0x7FFF) < 16384 ? amplitude : -amplitude;
    } else if (waveform == 2) {
        return (SINE[phase & 0x7FFF] * amplitude) >> 14;
    } else if (waveform == 3) {
        return (((phase & 0x7FFF) * amplitude) >> 14) - amplitude;
    } else if (waveform == 4) {
        return NOISE[(phase / 2607) & 0x7FFF] * amplitude;
    } else {
        return 0;
    }
}

jvm::JArray<int> SynthInstrument::getSamples(int sampleCount, int duration) {
    ArrayUtils::clear(samples, 0, sampleCount);
    if (duration < 10) {
        return samples;
    }
    double sampleDuration = (double)sampleCount / ((double)duration + 0.0);
    phaseEnvelope->reset();
    amplitudeEnvelope->reset();
    int phaseModRange = 0;
    int phaseModMin = 0;
    int phaseModPhase = 0;
    if (phaseModulationEnvelope != nullptr) {
        phaseModulationEnvelope->reset();
        phaseModulationAmplitudeEnvelope->reset();
        phaseModRange = jvm::d2i(((double)(phaseModulationEnvelope->maxInterval - phaseModulationEnvelope->minInterval) * 32.768 / sampleDuration));
        phaseModMin = jvm::d2i(((double)phaseModulationEnvelope->minInterval * 32.768 / sampleDuration));
    }
    int ampModRange = 0;
    int ampModMin = 0;
    int ampModPhase = 0;
    if (amplitudeModulationEnvelope != nullptr) {
        amplitudeModulationEnvelope->reset();
        amplitudeModulationAmplitudeEnvelope->reset();
        ampModRange = jvm::d2i(((double)(amplitudeModulationEnvelope->maxInterval - amplitudeModulationEnvelope->minInterval) * 32.768 / sampleDuration));
        ampModMin = jvm::d2i(((double)amplitudeModulationEnvelope->minInterval * 32.768 / sampleDuration));
    }
    int i = 0;
    for (i = 0; i < 5; i++) {
        if (harmonicVolume[i] != 0) {
            oscillatorTimes[i] = 0;
            oscillatorStartSamples[i] = jvm::d2i(((double)harmonicDelay[i] * sampleDuration));
            scaledOscillatorAmplitudes[i] = (harmonicVolume[i] << 14) / 100;
            oscillatorIntervalRanges[i] = jvm::d2i(((double)(phaseEnvelope->maxInterval - phaseEnvelope->minInterval) * 32.768 * std::pow(1.0057929410678534, (double)harmonicSemitone[i]) / sampleDuration));
            oscillatorMinIntervals[i] = jvm::d2i(((double)phaseEnvelope->minInterval * 32.768 / sampleDuration));
        }
    }
    int phaseLevel = 0;
    int ampLevel = 0;
    int modLevel = 0;
    int modAmpLevel = 0;
    for (i = 0; i < sampleCount; i++) {
        phaseLevel = phaseEnvelope->nextLevel(sampleCount);
        ampLevel = amplitudeEnvelope->nextLevel(sampleCount);
        if (phaseModulationEnvelope != nullptr) {
            modLevel = phaseModulationEnvelope->nextLevel(sampleCount);
            modAmpLevel = phaseModulationAmplitudeEnvelope->nextLevel(sampleCount);
            phaseLevel += evaluateWaveform(phaseModPhase, modAmpLevel, phaseModulationEnvelope->wavetable) >> 1;
            phaseModPhase += ((modLevel * phaseModRange) >> 16) + phaseModMin;
        }
        if (amplitudeModulationEnvelope != nullptr) {
            modLevel = amplitudeModulationEnvelope->nextLevel(sampleCount);
            modAmpLevel = amplitudeModulationAmplitudeEnvelope->nextLevel(sampleCount);
            ampLevel = (ampLevel * ((evaluateWaveform(ampModPhase, modAmpLevel, amplitudeModulationEnvelope->wavetable) >> 1) + 32768)) >> 15;
            ampModPhase += ((modLevel * ampModRange) >> 16) + ampModMin;
        }
        for (modLevel = 0; modLevel < 5; modLevel++) {
            if (harmonicVolume[modLevel] != 0) {
                modAmpLevel = i + oscillatorStartSamples[modLevel];
                if (modAmpLevel < sampleCount) {
                    samples[modAmpLevel] += evaluateWaveform(oscillatorTimes[modLevel], (ampLevel * scaledOscillatorAmplitudes[modLevel]) >> 15, phaseEnvelope->wavetable);
                    oscillatorTimes[modLevel] += ((phaseLevel * oscillatorIntervalRanges[modLevel]) >> 16) + oscillatorMinIntervals[modLevel];
                }
            }
        }
    }
    int gateLevel = 0;
    if (gateClosedPhaseEnvelope != nullptr) {
        gateClosedPhaseEnvelope->reset();
        gateOpenPhaseEnvelope->reset();
        i = 0;
        bool gateClosed = true;
        for (modLevel = 0; modLevel < sampleCount; modLevel++) {
            modAmpLevel = gateClosedPhaseEnvelope->nextLevel(sampleCount);
            gateLevel = gateOpenPhaseEnvelope->nextLevel(sampleCount);
            if (gateClosed) {
                phaseLevel = gateClosedPhaseEnvelope->minInterval + (((gateClosedPhaseEnvelope->maxInterval - gateClosedPhaseEnvelope->minInterval) * modAmpLevel) >> 8);
            } else {
                phaseLevel = gateClosedPhaseEnvelope->minInterval + (((gateClosedPhaseEnvelope->maxInterval - gateClosedPhaseEnvelope->minInterval) * gateLevel) >> 8);
            }
            i += 256;
            if (i >= phaseLevel) {
                i = 0;
                gateClosed = !gateClosed;
            }
            if (gateClosed) {
                samples[modLevel] = 0;
            }
        }
    }
    if (reverbDelay > 0 && reverbVolume > 0) {
        i = jvm::d2i(((double)reverbDelay * sampleDuration));
        for (phaseLevel = i; phaseLevel < sampleCount; phaseLevel++) {
            samples[phaseLevel] += samples[phaseLevel - i] * reverbVolume / 100;
        }
    }
    if ((filter->pairs[0] > 0) || (filter->pairs[1] > 0)) {
        filterEnvelope->reset();
        i = filterEnvelope->nextLevel(sampleCount + 1);
        phaseLevel = filter->compute(0, (float)i / 65536.0f);
        ampLevel = filter->compute(1, (float)i / 65536.0f);
        if (sampleCount >= phaseLevel + ampLevel) {
            modLevel = 0;
            modAmpLevel = ampLevel;
            if (ampLevel > sampleCount - phaseLevel) {
                modAmpLevel = sampleCount - phaseLevel;
            }
            int j = 0;
            while (modLevel < modAmpLevel) {
                gateLevel = (int)(((int64_t)samples[modLevel + phaseLevel] * (int64_t)SynthFilter::inverseA0) >> 16);
                for (j = 0; j < phaseLevel; j++) {
                    gateLevel += (int)(((int64_t)samples[modLevel + phaseLevel - j - 1] * (int64_t)SynthFilter::coefficients[0][j]) >> 16);
                }
                for (j = 0; j < modLevel; j++) {
                    gateLevel -= (int)(((int64_t)samples[modLevel - j - 1] * (int64_t)SynthFilter::coefficients[1][j]) >> 16);
                }
                samples[modLevel] = gateLevel;
                i = filterEnvelope->nextLevel(sampleCount + 1);
                modLevel++;
            }
            modAmpLevel = 128;
            while (true) {
                if (modAmpLevel > sampleCount - phaseLevel) {
                    modAmpLevel = sampleCount - phaseLevel;
                }
                while (modLevel < modAmpLevel) {
                    gateLevel = (int)(((int64_t)samples[modLevel + phaseLevel] * (int64_t)SynthFilter::inverseA0) >> 16);
                    for (j = 0; j < phaseLevel; j++) {
                        gateLevel += (int)(((int64_t)samples[modLevel + phaseLevel - j - 1] * (int64_t)SynthFilter::coefficients[0][j]) >> 16);
                    }
                    for (j = 0; j < ampLevel; j++) {
                        gateLevel -= (int)(((int64_t)samples[modLevel - j - 1] * (int64_t)SynthFilter::coefficients[1][j]) >> 16);
                    }
                    samples[modLevel] = gateLevel;
                    i = filterEnvelope->nextLevel(sampleCount + 1);
                    modLevel++;
                }
                if (modLevel >= sampleCount - phaseLevel) {
                    while (modLevel < sampleCount) {
                        gateLevel = 0;
                        for (j = modLevel + phaseLevel - sampleCount; j < phaseLevel; j++) {
                            gateLevel += (int)(((int64_t)samples[modLevel + phaseLevel - j - 1] * (int64_t)SynthFilter::coefficients[0][j]) >> 16);
                        }
                        for (j = 0; j < ampLevel; j++) {
                            gateLevel -= (int)(((int64_t)samples[modLevel - j - 1] * (int64_t)SynthFilter::coefficients[1][j]) >> 16);
                        }
                        samples[modLevel] = gateLevel;
                        filterEnvelope->nextLevel(sampleCount + 1);
                        modLevel++;
                    }
                    break;
                }
                phaseLevel = filter->compute(0, (float)i / 65536.0f);
                ampLevel = filter->compute(1, (float)i / 65536.0f);
                modAmpLevel += 128;
            }
        }
    }
    for (i = 0; i < sampleCount; i++) {
        if (samples[i] < -32768) {
            samples[i] = -32768;
        }
        if (samples[i] > 32767) {
            samples[i] = 32767;
        }
    }
    return samples;
}

void SynthInstrument::decode(jvm::Ref<Buffer> buffer) {
    phaseEnvelope = jvm::jnew<SynthEnvelope>();
    phaseEnvelope->decode(buffer);
    amplitudeEnvelope = jvm::jnew<SynthEnvelope>();
    amplitudeEnvelope->decode(buffer);
    int check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        phaseModulationEnvelope = jvm::jnew<SynthEnvelope>();
        phaseModulationEnvelope->decode(buffer);
        phaseModulationAmplitudeEnvelope = jvm::jnew<SynthEnvelope>();
        phaseModulationAmplitudeEnvelope->decode(buffer);
    }
    check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        amplitudeModulationEnvelope = jvm::jnew<SynthEnvelope>();
        amplitudeModulationEnvelope->decode(buffer);
        amplitudeModulationAmplitudeEnvelope = jvm::jnew<SynthEnvelope>();
        amplitudeModulationAmplitudeEnvelope->decode(buffer);
    }
    check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        gateClosedPhaseEnvelope = jvm::jnew<SynthEnvelope>();
        gateClosedPhaseEnvelope->decode(buffer);
        gateOpenPhaseEnvelope = jvm::jnew<SynthEnvelope>();
        gateOpenPhaseEnvelope->decode(buffer);
    }
    for (int i = 0; i < 10; i++) {
        int volume = buffer->gsmarts();
        if (volume == 0) {
            break;
        }
        harmonicVolume[i] = volume;
        harmonicSemitone[i] = buffer->gsmart();
        harmonicDelay[i] = buffer->gsmarts();
    }
    reverbDelay = buffer->gsmarts();
    reverbVolume = buffer->gsmarts();
    length = buffer->g2();
    start = buffer->g2();
    filter = jvm::jnew<SynthFilter>();
    filterEnvelope = jvm::jnew<SynthEnvelope>();
    filter->decode(buffer, filterEnvelope);
}

// static initializers, in Java's textual order
void SynthInstrument::clinit() {
    samples = jvm::JArray<int>(GlobalConfig::AUDIO_SAMPLE_RATE * 10);
    oscillatorIntervalRanges = jvm::JArray<int>(5);
    oscillatorMinIntervals = jvm::JArray<int>(5);
    oscillatorTimes = jvm::JArray<int>(5);
    oscillatorStartSamples = jvm::JArray<int>(5);
    scaledOscillatorAmplitudes = jvm::JArray<int>(5);
    NOISE = jvm::JArray<int>(32768);
    {
        jvm::Ref<jvm::JRandom> rand = jvm::jnew<jvm::JRandom>((int64_t)INT64_C(0));
        int i = 0;
        for (i = 0; i < 32768; i++) {
            SynthInstrument::NOISE[i] = (rand->nextInt() & 0x2) - 1;
        }
        SINE = jvm::JArray<int>(32768);
        for (i = 0; i < 32768; i++) {
            SINE[i] = jvm::d2i((std::sin((double)i / 5215.1903) * 16384.0));
        }
    }
}

} // namespace rt4
