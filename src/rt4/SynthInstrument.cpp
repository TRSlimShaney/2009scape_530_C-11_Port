// rt4/SynthInstrument.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SynthInstrument -------------------------------------------------------

jvm::JArray<jint> SynthInstrument::samples;
jvm::JArray<jint> SynthInstrument::oscillatorIntervalRanges;
jvm::JArray<jint> SynthInstrument::oscillatorMinIntervals;
jvm::JArray<jint> SynthInstrument::oscillatorTimes;
jvm::JArray<jint> SynthInstrument::oscillatorStartSamples;
jvm::JArray<jint> SynthInstrument::scaledOscillatorAmplitudes;
jvm::JArray<jint> SynthInstrument::NOISE;
jvm::JArray<jint> SynthInstrument::SINE;

SynthInstrument::SynthInstrument() {
    this->harmonicVolume = jvm::JArray<jint>{0, 0, 0, 0, 0};  // field initializer
    this->harmonicDelay = jvm::JArray<jint>{0, 0, 0, 0, 0};  // field initializer
    this->harmonicSemitone = jvm::JArray<jint>{0, 0, 0, 0, 0};  // field initializer
}

SynthInstrument::~SynthInstrument() {
}

// client!pj.a (III)I
jint SynthInstrument::evaluateWaveform(jint phase, jint amplitude, jint waveform) {
    if (waveform == 1) {
        return (phase & 0x7FFF) < 16384 ? amplitude : -amplitude;
    } else if (waveform == 2) {
        return (SynthInstrument::SINE[phase & 0x7FFF] * amplitude) >> 14;
    } else if (waveform == 3) {
        return (((phase & 0x7FFF) * amplitude) >> 14) - amplitude;
    } else if (waveform == 4) {
        return SynthInstrument::NOISE[(phase / 2607) & 0x7FFF] * amplitude;
    } else {
        return 0;
    }
}

// client!pj.a (II)[I
jvm::JArray<jint> SynthInstrument::getSamples(jint sampleCount, jint duration) {
    ArrayUtils::clear(SynthInstrument::samples, 0, sampleCount);
    if (duration < 10) {
        return SynthInstrument::samples;
    }
    jdouble sampleDuration = (jdouble)sampleCount / ((jdouble)duration + 0.0);
    this->phaseEnvelope->reset();
    this->amplitudeEnvelope->reset();
    jint phaseModRange = 0;
    jint phaseModMin = 0;
    jint phaseModPhase = 0;
    if (this->phaseModulationEnvelope != nullptr) {
        this->phaseModulationEnvelope->reset();
        this->phaseModulationAmplitudeEnvelope->reset();
        phaseModRange = jvm::d2i(((jdouble)(this->phaseModulationEnvelope->maxInterval - this->phaseModulationEnvelope->minInterval) * 32.768 / sampleDuration));
        phaseModMin = jvm::d2i(((jdouble)this->phaseModulationEnvelope->minInterval * 32.768 / sampleDuration));
    }
    jint ampModRange = 0;
    jint ampModMin = 0;
    jint ampModPhase = 0;
    if (this->amplitudeModulationEnvelope != nullptr) {
        this->amplitudeModulationEnvelope->reset();
        this->amplitudeModulationAmplitudeEnvelope->reset();
        ampModRange = jvm::d2i(((jdouble)(this->amplitudeModulationEnvelope->maxInterval - this->amplitudeModulationEnvelope->minInterval) * 32.768 / sampleDuration));
        ampModMin = jvm::d2i(((jdouble)this->amplitudeModulationEnvelope->minInterval * 32.768 / sampleDuration));
    }
    jint i = 0;
    for (i = 0; i < 5; i++) {
        if (this->harmonicVolume[i] != 0) {
            SynthInstrument::oscillatorTimes[i] = 0;
            SynthInstrument::oscillatorStartSamples[i] = jvm::d2i(((jdouble)this->harmonicDelay[i] * sampleDuration));
            SynthInstrument::scaledOscillatorAmplitudes[i] = (this->harmonicVolume[i] << 14) / 100;
            SynthInstrument::oscillatorIntervalRanges[i] = jvm::d2i(((jdouble)(this->phaseEnvelope->maxInterval - this->phaseEnvelope->minInterval) * 32.768 * std::pow(1.0057929410678534, (jdouble)this->harmonicSemitone[i]) / sampleDuration));
            SynthInstrument::oscillatorMinIntervals[i] = jvm::d2i(((jdouble)this->phaseEnvelope->minInterval * 32.768 / sampleDuration));
        }
    }
    jint phaseLevel = 0;
    jint ampLevel = 0;
    jint modLevel = 0;
    jint modAmpLevel = 0;
    for (i = 0; i < sampleCount; i++) {
        phaseLevel = this->phaseEnvelope->nextLevel(sampleCount);
        ampLevel = this->amplitudeEnvelope->nextLevel(sampleCount);
        if (this->phaseModulationEnvelope != nullptr) {
            modLevel = this->phaseModulationEnvelope->nextLevel(sampleCount);
            modAmpLevel = this->phaseModulationAmplitudeEnvelope->nextLevel(sampleCount);
            phaseLevel += this->evaluateWaveform(phaseModPhase, modAmpLevel, this->phaseModulationEnvelope->wavetable) >> 1;
            phaseModPhase += ((modLevel * phaseModRange) >> 16) + phaseModMin;
        }
        if (this->amplitudeModulationEnvelope != nullptr) {
            modLevel = this->amplitudeModulationEnvelope->nextLevel(sampleCount);
            modAmpLevel = this->amplitudeModulationAmplitudeEnvelope->nextLevel(sampleCount);
            ampLevel = (ampLevel * ((this->evaluateWaveform(ampModPhase, modAmpLevel, this->amplitudeModulationEnvelope->wavetable) >> 1) + 32768)) >> 15;
            ampModPhase += ((modLevel * ampModRange) >> 16) + ampModMin;
        }
        for (modLevel = 0; modLevel < 5; modLevel++) {
            if (this->harmonicVolume[modLevel] != 0) {
                modAmpLevel = i + SynthInstrument::oscillatorStartSamples[modLevel];
                if (modAmpLevel < sampleCount) {
                    SynthInstrument::samples[modAmpLevel] += this->evaluateWaveform(SynthInstrument::oscillatorTimes[modLevel], (ampLevel * SynthInstrument::scaledOscillatorAmplitudes[modLevel]) >> 15, this->phaseEnvelope->wavetable);
                    SynthInstrument::oscillatorTimes[modLevel] += ((phaseLevel * SynthInstrument::oscillatorIntervalRanges[modLevel]) >> 16) + SynthInstrument::oscillatorMinIntervals[modLevel];
                }
            }
        }
    }
    jint gateLevel = 0;
    if (this->gateClosedPhaseEnvelope != nullptr) {
        this->gateClosedPhaseEnvelope->reset();
        this->gateOpenPhaseEnvelope->reset();
        i = 0;
        jboolean gateClosed = true;
        for (modLevel = 0; modLevel < sampleCount; modLevel++) {
            modAmpLevel = this->gateClosedPhaseEnvelope->nextLevel(sampleCount);
            gateLevel = this->gateOpenPhaseEnvelope->nextLevel(sampleCount);
            if (gateClosed) {
                phaseLevel = this->gateClosedPhaseEnvelope->minInterval + (((this->gateClosedPhaseEnvelope->maxInterval - this->gateClosedPhaseEnvelope->minInterval) * modAmpLevel) >> 8);
            } else {
                phaseLevel = this->gateClosedPhaseEnvelope->minInterval + (((this->gateClosedPhaseEnvelope->maxInterval - this->gateClosedPhaseEnvelope->minInterval) * gateLevel) >> 8);
            }
            i += 256;
            if (i >= phaseLevel) {
                i = 0;
                gateClosed = !gateClosed;
            }
            if (gateClosed) {
                SynthInstrument::samples[modLevel] = 0;
            }
        }
    }
    if (this->reverbDelay > 0 && this->reverbVolume > 0) {
        i = jvm::d2i(((jdouble)this->reverbDelay * sampleDuration));
        for (phaseLevel = i; phaseLevel < sampleCount; phaseLevel++) {
            SynthInstrument::samples[phaseLevel] += SynthInstrument::samples[phaseLevel - i] * this->reverbVolume / 100;
        }
    }
    if ((this->filter->pairs[0] > 0) || (this->filter->pairs[1] > 0)) {
        this->filterEnvelope->reset();
        i = this->filterEnvelope->nextLevel(sampleCount + 1);
        phaseLevel = this->filter->compute(0, (jfloat)i / 65536.0f);
        ampLevel = this->filter->compute(1, (jfloat)i / 65536.0f);
        if (sampleCount >= phaseLevel + ampLevel) {
            modLevel = 0;
            modAmpLevel = ampLevel;
            if (ampLevel > sampleCount - phaseLevel) {
                modAmpLevel = sampleCount - phaseLevel;
            }
            jint j = 0;
            while (modLevel < modAmpLevel) {
                gateLevel = (jint)(((jlong)SynthInstrument::samples[modLevel + phaseLevel] * (jlong)SynthFilter::inverseA0) >> 16);
                for (j = 0; j < phaseLevel; j++) {
                    gateLevel += (jint)(((jlong)SynthInstrument::samples[modLevel + phaseLevel - j - 1] * (jlong)SynthFilter::coefficients[0][j]) >> 16);
                }
                for (j = 0; j < modLevel; j++) {
                    gateLevel -= (jint)(((jlong)SynthInstrument::samples[modLevel - j - 1] * (jlong)SynthFilter::coefficients[1][j]) >> 16);
                }
                SynthInstrument::samples[modLevel] = gateLevel;
                i = this->filterEnvelope->nextLevel(sampleCount + 1);
                modLevel++;
            }
            modAmpLevel = 128;
            while (true) {
                if (modAmpLevel > sampleCount - phaseLevel) {
                    modAmpLevel = sampleCount - phaseLevel;
                }
                while (modLevel < modAmpLevel) {
                    gateLevel = (jint)(((jlong)SynthInstrument::samples[modLevel + phaseLevel] * (jlong)SynthFilter::inverseA0) >> 16);
                    for (j = 0; j < phaseLevel; j++) {
                        gateLevel += (jint)(((jlong)SynthInstrument::samples[modLevel + phaseLevel - j - 1] * (jlong)SynthFilter::coefficients[0][j]) >> 16);
                    }
                    for (j = 0; j < ampLevel; j++) {
                        gateLevel -= (jint)(((jlong)SynthInstrument::samples[modLevel - j - 1] * (jlong)SynthFilter::coefficients[1][j]) >> 16);
                    }
                    SynthInstrument::samples[modLevel] = gateLevel;
                    i = this->filterEnvelope->nextLevel(sampleCount + 1);
                    modLevel++;
                }
                if (modLevel >= sampleCount - phaseLevel) {
                    while (modLevel < sampleCount) {
                        gateLevel = 0;
                        for (j = modLevel + phaseLevel - sampleCount; j < phaseLevel; j++) {
                            gateLevel += (jint)(((jlong)SynthInstrument::samples[modLevel + phaseLevel - j - 1] * (jlong)SynthFilter::coefficients[0][j]) >> 16);
                        }
                        for (j = 0; j < ampLevel; j++) {
                            gateLevel -= (jint)(((jlong)SynthInstrument::samples[modLevel - j - 1] * (jlong)SynthFilter::coefficients[1][j]) >> 16);
                        }
                        SynthInstrument::samples[modLevel] = gateLevel;
                        this->filterEnvelope->nextLevel(sampleCount + 1);
                        modLevel++;
                    }
                    break;
                }
                phaseLevel = this->filter->compute(0, (jfloat)i / 65536.0f);
                ampLevel = this->filter->compute(1, (jfloat)i / 65536.0f);
                modAmpLevel += 128;
            }
        }
    }
    for (i = 0; i < sampleCount; i++) {
        if (SynthInstrument::samples[i] < -32768) {
            SynthInstrument::samples[i] = -32768;
        }
        if (SynthInstrument::samples[i] > 32767) {
            SynthInstrument::samples[i] = 32767;
        }
    }
    return SynthInstrument::samples;
}

// client!pj.a (Lclient!wa;)V
void SynthInstrument::decode(jvm::Ref<Buffer> buffer) {
    this->phaseEnvelope = jvm::jnew<SynthEnvelope>();
    this->phaseEnvelope->decode(buffer);
    this->amplitudeEnvelope = jvm::jnew<SynthEnvelope>();
    this->amplitudeEnvelope->decode(buffer);
    jint check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        this->phaseModulationEnvelope = jvm::jnew<SynthEnvelope>();
        this->phaseModulationEnvelope->decode(buffer);
        this->phaseModulationAmplitudeEnvelope = jvm::jnew<SynthEnvelope>();
        this->phaseModulationAmplitudeEnvelope->decode(buffer);
    }
    check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        this->amplitudeModulationEnvelope = jvm::jnew<SynthEnvelope>();
        this->amplitudeModulationEnvelope->decode(buffer);
        this->amplitudeModulationAmplitudeEnvelope = jvm::jnew<SynthEnvelope>();
        this->amplitudeModulationAmplitudeEnvelope->decode(buffer);
    }
    check = buffer->g1();
    if (check != 0) {
        buffer->offset--;
        this->gateClosedPhaseEnvelope = jvm::jnew<SynthEnvelope>();
        this->gateClosedPhaseEnvelope->decode(buffer);
        this->gateOpenPhaseEnvelope = jvm::jnew<SynthEnvelope>();
        this->gateOpenPhaseEnvelope->decode(buffer);
    }
    for (jint i = 0; i < 10; i++) {
        jint volume = buffer->gsmarts();
        if (volume == 0) {
            break;
        }
        this->harmonicVolume[i] = volume;
        this->harmonicSemitone[i] = buffer->gsmart();
        this->harmonicDelay[i] = buffer->gsmarts();
    }
    this->reverbDelay = buffer->gsmarts();
    this->reverbVolume = buffer->gsmarts();
    this->length = buffer->g2();
    this->start = buffer->g2();
    this->filter = jvm::jnew<SynthFilter>();
    this->filterEnvelope = jvm::jnew<SynthEnvelope>();
    this->filter->decode(buffer, this->filterEnvelope);
}

// static initializers, in Java's textual order
void SynthInstrument::clinit() {
    samples = jvm::JArray<jint>(GlobalConfig::AUDIO_SAMPLE_RATE * 10);
    oscillatorIntervalRanges = jvm::JArray<jint>(5);
    oscillatorMinIntervals = jvm::JArray<jint>(5);
    oscillatorTimes = jvm::JArray<jint>(5);
    oscillatorStartSamples = jvm::JArray<jint>(5);
    scaledOscillatorAmplitudes = jvm::JArray<jint>(5);
    NOISE = jvm::JArray<jint>(32768);
    {
        jvm::Ref<jvm::JRandom> rand = jvm::jnew<jvm::JRandom>((jlong)INT64_C(0));
        jint i = 0;
        for (i = 0; i < 32768; i++) {
            SynthInstrument::NOISE[i] = (rand->nextInt() & 0x2) - 1;
        }
        SynthInstrument::SINE = jvm::JArray<jint>(32768);
        for (i = 0; i < 32768; i++) {
            SynthInstrument::SINE[i] = jvm::d2i((std::sin((jdouble)i / 5215.1903) * 16384.0));
        }
    }
}


} // namespace rt4
