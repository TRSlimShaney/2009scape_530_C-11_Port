#include "rt4/SoundPcmStream.h"

#include <cmath>

#include "rt4/AudioChannel.h"
#include "rt4/PcmSound.h"
#include "rt4/PcmStream.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SoundPcmStream::SoundPcmStream(jvm::Ref<PcmSound> sound, int sampleRate, int volume) {
    this->sound = sound;
    start = sound->start;
    end = sound->end;
    pingPongLoop = sound->pingPongLoop;
    this->sampleRate = sampleRate;
    this->volume = volume;
    pan = 8192;
    samplePosition = 0;
    recalculateChannelVolumes();
}

SoundPcmStream::SoundPcmStream(jvm::Ref<PcmSound> sound, int sampleRate, int volume, int pan) {
    this->sound = sound;
    start = sound->start;
    end = sound->end;
    pingPongLoop = sound->pingPongLoop;
    this->sampleRate = sampleRate;
    this->volume = volume;
    this->pan = pan;
    samplePosition = 0;
    recalculateChannelVolumes();
}

SoundPcmStream::~SoundPcmStream() {
}

jvm::Ref<SoundPcmStream> SoundPcmStream::create(jvm::Ref<PcmSound> sound, int volume) {
    return (sound->samples == nullptr) || (sound->samples.length() == 0) ? jvm::Ref<SoundPcmStream>() : jvm::jnew<SoundPcmStream>(sound, (int)(jvm::ldiv((int64_t)sound->rate * INT64_C(256) * (int64_t)100, (AudioChannel::sampleRate * INT64_C(100)))), volume << 6);
}

int SoundPcmStream::mixForwardStereo(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    int scaledLeftVol = leftVol << 2;
    int scaledRightVol = rightVol << 2;
    int limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    int8_t sample = 0;
    int outIdx = 0;
    while (outPos < limit) {
        int sampleIdx1 = samplePos + 1;
        sample = samples[samplePos];
        outIdx = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        int outIdx2 = outIdx + 1;
        output[outIdx] += sample * scaledRightVol;
        int sampleIdx2 = sampleIdx1 + 1;
        int8_t sample2 = samples[sampleIdx1];
        int outIdx3 = outIdx2 + 1;
        output[outIdx2] += sample2 * scaledLeftVol;
        int outIdx4 = outIdx3 + 1;
        output[outIdx3] += sample2 * scaledRightVol;
        int sampleIdx3 = sampleIdx2 + 1;
        int8_t sample3 = samples[sampleIdx2];
        int outIdx5 = outIdx4 + 1;
        output[outIdx4] += sample3 * scaledLeftVol;
        int outIdx6 = outIdx5 + 1;
        output[outIdx5] += sample3 * scaledRightVol;
        samplePos = sampleIdx3 + 1;
        int8_t sample4 = samples[sampleIdx3];
        int outIdx7 = outIdx6 + 1;
        output[outIdx6] += sample4 * scaledLeftVol;
        outPos = outIdx7 + 1;
        output[outIdx7] += sample4 * scaledRightVol;
    }
    limit += 6;
    while (outPos < limit) {
        sample = samples[samplePos++];
        outIdx = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        outPos = outIdx + 1;
        output[outIdx] += sample * scaledRightVol;
    }
    stream->samplePosition = samplePos << 8;
    return outPos >> 1;
}

int SoundPcmStream::mixForwardStereoResampledFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    stream->currentVolume -= stream->volumeDelta * outPos;
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    int8_t sample = 0;
    int outIdxR = 0;
    int interpolated = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        interpolated = (sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        int rightIdx = outIdxR;
        outPos = outIdxR + 1;
        output[rightIdx] += (interpolated * rightVol) >> 6;
        rightVol += rightVolDelta;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = (outPos >> 1) + jvm::idiv((sampleEnd + rate - samplePos - 1), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    limit <<= 1;
    while (outPos < limit) {
        sample = samples[samplePos >> 8];
        interpolated = (sample << 8) + (lastSample - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        outIdxL = outIdxR;
        outPos = outIdxR + 1;
        output[outIdxL] += (interpolated * rightVol) >> 6;
        rightVol += rightVolDelta;
        samplePos += rate;
    }
    outIdxR = outPos >> 1;
    stream->currentVolume += stream->volumeDelta * outIdxR;
    stream->leftVolume = leftVol;
    stream->rightVolume = rightVol;
    stream->samplePosition = samplePos;
    return outIdxR;
}

int SoundPcmStream::mixForwardMonoResampledFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    stream->leftVolume -= stream->leftVolumeDelta * outPos;
    stream->rightVolume -= stream->rightVolumeDelta * outPos;
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    int8_t sample = 0;
    int outIdx = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF)) * vol) >> 6;
        vol += volDelta;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 1), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    while (outPos < limit) {
        sample = samples[samplePos >> 8];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (lastSample - sample) * (samplePos & 0xFF)) * vol) >> 6;
        vol += volDelta;
        samplePos += rate;
    }
    stream->leftVolume += stream->leftVolumeDelta * outPos;
    stream->rightVolume += stream->rightVolumeDelta * outPos;
    stream->currentVolume = vol;
    stream->samplePosition = samplePos;
    return outPos;
}

int SoundPcmStream::mixBackwardMonoResampled(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    int outIdx = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        int8_t sample = samples[sampleIdx - 1];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF)) * vol) >> 6;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += (((lastSample << 8) + (samples[samplePos >> 8] - lastSample) * (samplePos & 0xFF)) * vol) >> 6;
        samplePos += rate;
    }
    stream->samplePosition = samplePos;
    return outPos;
}

int SoundPcmStream::mixForwardMono(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    int scaledVol = vol << 2;
    int limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    limit -= 3;
    int outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        int curOut = output[outIdx];
        int sampleIdx1 = samplePos + 1;
        output[outIdx] = curOut + samples[samplePos] * scaledVol;
        int outIdx2 = outPos++;
        int curOut3 = output[outIdx2];
        int sampleIdx3 = sampleIdx1 + 1;
        output[outIdx2] = curOut3 + samples[sampleIdx1] * scaledVol;
        int outIdx4 = outPos++;
        int curOut5 = output[outIdx4];
        int sampleIdx5 = sampleIdx3 + 1;
        output[outIdx4] = curOut5 + samples[sampleIdx3] * scaledVol;
        int outIdx6 = outPos++;
        int curOut7 = output[outIdx6];
        samplePos = sampleIdx5 + 1;
        output[outIdx6] = curOut7 + samples[sampleIdx5] * scaledVol;
    }
    limit += 3;
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += samples[samplePos++] * scaledVol;
    }
    stream->samplePosition = samplePos << 8;
    return outPos;
}

int SoundPcmStream::mixForwardStereoFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    leftVol <<= 2;
    rightVol <<= 2;
    int scaledLeftVolDelta = leftVolDelta << 2;
    int scaledRightVolDelta = rightVolDelta << 2;
    int limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->currentVolume += stream->volumeDelta * (limit - outPos);
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    int8_t sample = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx1 = samplePos + 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        int nextLeftVol = leftVol + scaledLeftVolDelta;
        int outIdxL2 = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        int nextRightVol = rightVol + scaledRightVolDelta;
        int sampleIdx2 = sampleIdx1 + 1;
        int8_t sampleIdx3 = samples[sampleIdx1];
        int outIdxR2 = outIdxL2 + 1;
        output[outIdxL2] += sampleIdx3 * nextLeftVol;
        int nextLeftVol3 = nextLeftVol + scaledLeftVolDelta;
        int outIdxL4 = outIdxR2 + 1;
        output[outIdxR2] += sampleIdx3 * nextRightVol;
        int nextRightVol3 = nextRightVol + scaledRightVolDelta;
        int sampleIdx4 = sampleIdx2 + 1;
        int8_t sampleIdx5 = samples[sampleIdx2];
        int outIdxR4 = outIdxL4 + 1;
        output[outIdxL4] += sampleIdx5 * nextLeftVol3;
        int nextLeftVol5 = nextLeftVol3 + scaledLeftVolDelta;
        int outIdxL6 = outIdxR4 + 1;
        output[outIdxR4] += sampleIdx5 * nextRightVol3;
        int nextRightVol5 = nextRightVol3 + scaledRightVolDelta;
        samplePos = sampleIdx4 + 1;
        int8_t sample5 = samples[sampleIdx4];
        int outIdxR6 = outIdxL6 + 1;
        output[outIdxL6] += sample5 * nextLeftVol5;
        leftVol = nextLeftVol5 + scaledLeftVolDelta;
        outPos = outIdxR6 + 1;
        output[outIdxR6] += sample5 * nextRightVol5;
        rightVol = nextRightVol5 + scaledRightVolDelta;
    }
    limit += 6;
    while (outPos < limit) {
        sample = samples[samplePos++];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        leftVol += scaledLeftVolDelta;
        outPos = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        rightVol += scaledRightVolDelta;
    }
    stream->leftVolume = leftVol >> 2;
    stream->rightVolume = rightVol >> 2;
    stream->samplePosition = samplePos << 8;
    return outPos >> 1;
}

int SoundPcmStream::mixBackwardMonoFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    vol <<= 2;
    int scaledVolDelta = volDelta << 2;
    int limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->leftVolume += stream->leftVolumeDelta * (limit - outPos);
    stream->rightVolume += stream->rightVolumeDelta * (limit - outPos);
    limit -= 3;
    int outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        int curOut = output[outIdx];
        int sampleIdx1 = samplePos - 1;
        output[outIdx] = curOut + samples[samplePos] * vol;
        int nextVol2 = vol + scaledVolDelta;
        int outIdx2 = outPos++;
        int curOut2 = output[outIdx2];
        int sampleIdx2 = sampleIdx1 - 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * nextVol2;
        int nextVol4 = nextVol2 + scaledVolDelta;
        int outIdx3 = outPos++;
        int curOut3 = output[outIdx3];
        int sampleIdx3 = sampleIdx2 - 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * nextVol4;
        int nextVol6 = nextVol4 + scaledVolDelta;
        int outIdx4 = outPos++;
        int curOut4 = output[outIdx4];
        samplePos = sampleIdx3 - 1;
        output[outIdx4] = curOut4 + samples[sampleIdx3] * nextVol6;
        vol = nextVol6 + scaledVolDelta;
    }
    limit += 3;
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += samples[samplePos--] * vol;
        vol += scaledVolDelta;
    }
    stream->currentVolume = vol >> 2;
    stream->samplePosition = samplePos << 8;
    return outPos;
}

int SoundPcmStream::mixForwardMonoFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    vol <<= 2;
    int scaledVolDelta = volDelta << 2;
    int limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->leftVolume += stream->leftVolumeDelta * (limit - outPos);
    stream->rightVolume += stream->rightVolumeDelta * (limit - outPos);
    limit -= 3;
    int outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        int curOut = output[outIdx];
        int sampleIdx1 = samplePos + 1;
        output[outIdx] = curOut + samples[samplePos] * vol;
        int nextVol = vol + scaledVolDelta;
        int outIdx2 = outPos++;
        int curOut2 = output[outIdx2];
        int sampleIdx2 = sampleIdx1 + 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * nextVol;
        int nextVol2 = nextVol + scaledVolDelta;
        int outIdx3 = outPos++;
        int curOut3 = output[outIdx3];
        int sampleIdx3 = sampleIdx2 + 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * nextVol2;
        int nextVol3 = nextVol2 + scaledVolDelta;
        int outIdx4 = outPos++;
        int curOut4 = output[outIdx4];
        samplePos = sampleIdx3 + 1;
        output[outIdx4] = curOut4 + samples[sampleIdx3] * nextVol3;
        vol = nextVol3 + scaledVolDelta;
    }
    limit += 3;
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += samples[samplePos++] * vol;
        vol += scaledVolDelta;
    }
    stream->currentVolume = vol >> 2;
    stream->samplePosition = samplePos << 8;
    return outPos;
}

jvm::Ref<SoundPcmStream> SoundPcmStream::create(jvm::Ref<PcmSound> sound, int sampleRate, int volume, int pan) {
    return (sound->samples == nullptr) || (sound->samples.length() == 0) ? jvm::Ref<SoundPcmStream>() : jvm::jnew<SoundPcmStream>(sound, sampleRate, volume, pan);
}

int SoundPcmStream::mixForwardStereoResampled(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    int8_t sample = 0;
    int outIdxR = 0;
    int interpolated = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        interpolated = (sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        int rightIdx = outIdxR;
        outPos = outIdxR + 1;
        output[rightIdx] += (interpolated * rightVol) >> 6;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = (outPos >> 1) + jvm::idiv((sampleEnd + rate - samplePos - 1), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    limit <<= 1;
    while (outPos < limit) {
        sample = samples[samplePos >> 8];
        interpolated = (sample << 8) + (lastSample - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        outIdxL = outIdxR;
        outPos = outIdxR + 1;
        output[outIdxL] += (interpolated * rightVol) >> 6;
        samplePos += rate;
    }
    stream->samplePosition = samplePos;
    return outPos >> 1;
}

int SoundPcmStream::mixForwardMonoResampled(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    int8_t sample = 0;
    int outIdx = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF)) * vol) >> 6;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 1), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    while (outPos < limit) {
        sample = samples[samplePos >> 8];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (lastSample - sample) * (samplePos & 0xFF)) * vol) >> 6;
        samplePos += rate;
    }
    stream->samplePosition = samplePos;
    return outPos;
}

int SoundPcmStream::calculateRightVolume(int volume, int pan) {
    return pan < 0 ? -volume : jvm::d2i(((double)volume * std::sqrt((double)pan * 1.220703125E-4) + 0.5));
}

int SoundPcmStream::calculateLeftVolume(int volume, int pan) {
    return pan < 0 ? volume : jvm::d2i(((double)volume * std::sqrt((double)(16384 - pan) * 1.220703125E-4) + 0.5));
}

int SoundPcmStream::mixBackwardStereoResampled(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    int outIdxR = 0;
    int interpolated = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        int8_t sample = samples[sampleIdx - 1];
        interpolated = (sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        int rightIdx = outIdxR;
        outPos = outIdxR + 1;
        output[rightIdx] += (interpolated * rightVol) >> 6;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = (outPos >> 1) + jvm::idiv((sampleEnd + rate - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    limit <<= 1;
    while (outPos < limit) {
        interpolated = (lastSample << 8) + (samples[samplePos >> 8] - lastSample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        outIdxL = outIdxR;
        outPos = outIdxR + 1;
        output[outIdxL] += (interpolated * rightVol) >> 6;
        samplePos += rate;
    }
    stream->samplePosition = samplePos;
    return outPos >> 1;
}

int SoundPcmStream::mixBackwardMono(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    int scaledVol = vol << 2;
    int limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    limit -= 3;
    int outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        int curOut = output[outIdx];
        int sampleIdx1 = samplePos - 1;
        output[outIdx] = curOut + samples[samplePos] * scaledVol;
        int outIdx2 = outPos++;
        int curOut2 = output[outIdx2];
        int sampleIdx2 = sampleIdx1 - 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * scaledVol;
        int outIdx3 = outPos++;
        int curOut3 = output[outIdx3];
        int sampleIdx3 = sampleIdx2 - 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * scaledVol;
        int outIdx4 = outPos++;
        int curOut4 = output[outIdx4];
        samplePos = sampleIdx3 - 1;
        output[outIdx4] = curOut4 + samples[sampleIdx3] * scaledVol;
    }
    limit += 3;
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += samples[samplePos--] * scaledVol;
    }
    stream->samplePosition = samplePos << 8;
    return outPos;
}

int SoundPcmStream::mixBackwardMonoResampledFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int vol, int volDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    stream->leftVolume -= stream->leftVolumeDelta * outPos;
    stream->rightVolume -= stream->rightVolumeDelta * outPos;
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    int outIdx = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        int8_t sample = samples[sampleIdx - 1];
        outIdx = outPos++;
        output[outIdx] += (((sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF)) * vol) >> 6;
        vol += volDelta;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    while (outPos < limit) {
        outIdx = outPos++;
        output[outIdx] += (((lastSample << 8) + (samples[samplePos >> 8] - lastSample) * (samplePos & 0xFF)) * vol) >> 6;
        vol += volDelta;
        samplePos += rate;
    }
    stream->leftVolume += stream->leftVolumeDelta * outPos;
    stream->rightVolume += stream->rightVolumeDelta * outPos;
    stream->currentVolume = vol;
    stream->samplePosition = samplePos;
    return outPos;
}

int SoundPcmStream::mixBackwardStereo(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    int scaledLeftVol = leftVol << 2;
    int scaledRightVol = rightVol << 2;
    int limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    int8_t sample = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx1 = samplePos - 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        int outIdxL2 = outIdxL + 1;
        output[outIdxL] += sample * scaledRightVol;
        int sampleIdx2 = sampleIdx1 - 1;
        int8_t sample2 = samples[sampleIdx1];
        int outIdxR = outIdxL2 + 1;
        output[outIdxL2] += sample2 * scaledLeftVol;
        int outIdxR2 = outIdxR + 1;
        output[outIdxR] += sample2 * scaledRightVol;
        int sampleIdx3 = sampleIdx2 - 1;
        int8_t sample3 = samples[sampleIdx2];
        int outIdxL3 = outIdxR2 + 1;
        output[outIdxR2] += sample3 * scaledLeftVol;
        int outIdxL4 = outIdxL3 + 1;
        output[outIdxL3] += sample3 * scaledRightVol;
        samplePos = sampleIdx3 - 1;
        int8_t sample4 = samples[sampleIdx3];
        int outIdxR3 = outIdxL4 + 1;
        output[outIdxL4] += sample4 * scaledLeftVol;
        outPos = outIdxR3 + 1;
        output[outIdxR3] += sample4 * scaledRightVol;
    }
    limit += 6;
    while (outPos < limit) {
        sample = samples[samplePos--];
        outIdxL = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        outPos = outIdxL + 1;
        output[outIdxL] += sample * scaledRightVol;
    }
    stream->samplePosition = samplePos << 8;
    return outPos >> 1;
}

int SoundPcmStream::mixBackwardStereoResampledFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream, int rate, int lastSample) {
    stream->currentVolume -= stream->volumeDelta * outPos;
    int limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    int outIdxR = 0;
    int interpolated = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx = samplePos >> 8;
        int8_t sample = samples[sampleIdx - 1];
        interpolated = (sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        int rightIdx = outIdxR;
        outPos = outIdxR + 1;
        output[rightIdx] += (interpolated * rightVol) >> 6;
        rightVol += rightVolDelta;
        samplePos += rate;
    }
    if ((rate == 0) || ((limit = (outPos >> 1) + jvm::idiv((sampleEnd + rate - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    limit <<= 1;
    while (outPos < limit) {
        interpolated = (lastSample << 8) + (samples[samplePos >> 8] - lastSample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        outIdxL = outIdxR;
        outPos = outIdxR + 1;
        output[outIdxL] += (interpolated * rightVol) >> 6;
        rightVol += rightVolDelta;
        samplePos += rate;
    }
    outIdxR = outPos >> 1;
    stream->currentVolume += stream->volumeDelta * outIdxR;
    stream->leftVolume = leftVol;
    stream->rightVolume = rightVol;
    stream->samplePosition = samplePos;
    return outIdxR;
}

int SoundPcmStream::mixBackwardStereoFading(jvm::JArray<int8_t> samples, jvm::JArray<int> output, int samplePos, int outPos, int leftVol, int rightVol, int leftVolDelta, int rightVolDelta, int maxOutPos, int sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    int endSampleIdx = sampleEnd >> 8;
    leftVol <<= 2;
    rightVol <<= 2;
    int scaledLeftVolDelta = leftVolDelta << 2;
    int scaledRightVolDelta = rightVolDelta << 2;
    int limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->currentVolume += stream->volumeDelta * (limit - outPos);
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    int8_t sample = 0;
    int outIdxL = 0;
    while (outPos < limit) {
        int sampleIdx1 = samplePos - 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        int nextLeftVol = leftVol + scaledLeftVolDelta;
        int outIdxR = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        int nextRightVol = rightVol + scaledRightVolDelta;
        int sampleIdx2 = sampleIdx1 - 1;
        int8_t sample2 = samples[sampleIdx1];
        int outIdxR2 = outIdxR + 1;
        output[outIdxR] += sample2 * nextLeftVol;
        int nextLeftVol2 = nextLeftVol + scaledLeftVolDelta;
        int outIdxL3 = outIdxR2 + 1;
        output[outIdxR2] += sample2 * nextRightVol;
        int nextRightVol2 = nextRightVol + scaledRightVolDelta;
        int sampleIdx3 = sampleIdx2 - 1;
        int8_t sample3 = samples[sampleIdx2];
        int outIdxR3 = outIdxL3 + 1;
        output[outIdxL3] += sample3 * nextLeftVol2;
        int nextLeftVol3 = nextLeftVol2 + scaledLeftVolDelta;
        int outIdxL4 = outIdxR3 + 1;
        output[outIdxR3] += sample3 * nextRightVol2;
        int nextRightVol3 = nextRightVol2 + scaledRightVolDelta;
        samplePos = sampleIdx3 - 1;
        int8_t sample5 = samples[sampleIdx3];
        int outIdxR5 = outIdxL4 + 1;
        output[outIdxL4] += sample5 * nextLeftVol3;
        leftVol = nextLeftVol3 + scaledLeftVolDelta;
        outPos = outIdxR5 + 1;
        output[outIdxR5] += sample5 * nextRightVol3;
        rightVol = nextRightVol3 + scaledRightVolDelta;
    }
    limit += 6;
    while (outPos < limit) {
        sample = samples[samplePos--];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        leftVol += scaledLeftVolDelta;
        outPos = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        rightVol += scaledRightVolDelta;
    }
    stream->leftVolume = leftVol >> 2;
    stream->rightVolume = rightVol >> 2;
    stream->samplePosition = samplePos << 8;
    return outPos >> 1;
}

void SoundPcmStream::read(jvm::JArray<int> buffer, int offset, int length) {
    JSYNCHRONIZED(monitor);
    if (volume == 0 && fadeRemaining == 0) {
        skip(length);
        return;
    }
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->sound);
    int loopStart = start << 8;
    int loopEnd = end << 8;
    int sampleLength = sound->samples.length() << 8;
    int loopLength = loopEnd - loopStart;
    if (loopLength <= 0) {
        loopCount = 0;
    }
    int pos = offset;
    int endPos = length + offset;
    if (samplePosition < 0) {
        if (sampleRate <= 0) {
            cancelTransition();
            unlink();
            return;
        }
        samplePosition = 0;
    }
    if (samplePosition >= sampleLength) {
        if (sampleRate >= 0) {
            cancelTransition();
            unlink();
            return;
        }
        samplePosition = sampleLength - 1;
    }
    if (loopCount >= 0) {
        if (loopCount > 0) {
            if (pingPongLoop) {
                {
                    if (sampleRate < 0) {
                        pos = readBackward(buffer, offset, loopStart, endPos, (int)sound->samples[start]);
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        samplePosition = loopStart + loopStart - samplePosition - 1;
                        sampleRate = -sampleRate;
                        if (--loopCount == 0) {
                            goto loopDone_break1;
                        }
                    }
                    do {
                        pos = readForward(buffer, pos, loopEnd, endPos, (int)sound->samples[end - 1]);
                        if (samplePosition < loopEnd) {
                            return;
                        }
                        samplePosition = loopEnd + loopEnd - samplePosition - 1;
                        sampleRate = -sampleRate;
                        if (--loopCount == 0) {
                            break;
                        }
                        pos = readBackward(buffer, pos, loopStart, endPos, (int)sound->samples[start]);
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        samplePosition = loopStart + loopStart - samplePosition - 1;
                        sampleRate = -sampleRate;
                    } while (--loopCount != 0);
                }
                loopDone_break1:;
            } else {
                int loopSkips = 0;
                if (sampleRate < 0) {
                    while (true) {
                        pos = readBackward(buffer, pos, loopStart, endPos, (int)sound->samples[end - 1]);
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        loopSkips = jvm::idiv((loopEnd - samplePosition - 1), loopLength);
                        if (loopSkips >= loopCount) {
                            samplePosition += loopLength * loopCount;
                            loopCount = 0;
                            break;
                        }
                        samplePosition += loopLength * loopSkips;
                        loopCount -= loopSkips;
                    }
                } else {
                    while (true) {
                        pos = readForward(buffer, pos, loopEnd, endPos, (int)sound->samples[start]);
                        if (samplePosition < loopEnd) {
                            return;
                        }
                        loopSkips = jvm::idiv((samplePosition - loopStart), loopLength);
                        if (loopSkips >= loopCount) {
                            samplePosition -= loopLength * loopCount;
                            loopCount = 0;
                            break;
                        }
                        samplePosition -= loopLength * loopSkips;
                        loopCount -= loopSkips;
                    }
                }
            }
        }
        if (sampleRate < 0) {
            readBackward(buffer, pos, 0, endPos, 0);
            if (samplePosition < 0) {
                samplePosition = -1;
                cancelTransition();
                unlink();
            }
        } else {
            readForward(buffer, pos, sampleLength, endPos, 0);
            if (samplePosition >= sampleLength) {
                samplePosition = sampleLength;
                cancelTransition();
                unlink();
            }
        }
    } else if (pingPongLoop) {
        if (sampleRate < 0) {
            pos = readBackward(buffer, offset, loopStart, endPos, (int)sound->samples[start]);
            if (samplePosition >= loopStart) {
                return;
            }
            samplePosition = loopStart + loopStart - samplePosition - 1;
            sampleRate = -sampleRate;
        }
        while (true) {
            pos = readForward(buffer, pos, loopEnd, endPos, (int)sound->samples[end - 1]);
            if (samplePosition < loopEnd) {
                return;
            }
            samplePosition = loopEnd + loopEnd - samplePosition - 1;
            sampleRate = -sampleRate;
            pos = readBackward(buffer, pos, loopStart, endPos, (int)sound->samples[start]);
            if (samplePosition >= loopStart) {
                return;
            }
            samplePosition = loopStart + loopStart - samplePosition - 1;
            sampleRate = -sampleRate;
        }
    } else if (sampleRate < 0) {
        while (true) {
            pos = readBackward(buffer, pos, loopStart, endPos, (int)sound->samples[end - 1]);
            if (samplePosition >= loopStart) {
                return;
            }
            samplePosition = loopEnd - jvm::irem((loopEnd - 1 - samplePosition), loopLength) - 1;
        }
    } else {
        while (true) {
            pos = readForward(buffer, pos, loopEnd, endPos, (int)sound->samples[start]);
            if (samplePosition < loopEnd) {
                return;
            }
            samplePosition = loopStart + jvm::irem((samplePosition - loopStart), loopLength);
        }
    }
}

bool SoundPcmStream::applyVolumeTransition() {
    int targetVolume = volume;
    int targetLeftVol = 0;
    int targetRightVol = 0;
    if (targetVolume == INT32_MIN) {
        targetRightVol = 0;
        targetLeftVol = 0;
        targetVolume = 0;
    } else {
        targetLeftVol = calculateLeftVolume(targetVolume, pan);
        targetRightVol = calculateRightVolume(targetVolume, pan);
    }
    if ((currentVolume != targetVolume) || (leftVolume != targetLeftVol) || (rightVolume != targetRightVol)) {
        if (currentVolume < targetVolume) {
            volumeDelta = 1;
            fadeRemaining = targetVolume - currentVolume;
        } else if (currentVolume > targetVolume) {
            volumeDelta = -1;
            fadeRemaining = currentVolume - targetVolume;
        } else {
            volumeDelta = 0;
        }
        if (leftVolume < targetLeftVol) {
            leftVolumeDelta = 1;
            if ((fadeRemaining == 0) || (fadeRemaining > targetLeftVol - leftVolume)) {
                fadeRemaining = targetLeftVol - leftVolume;
            }
        } else if (leftVolume > targetLeftVol) {
            leftVolumeDelta = -1;
            if ((fadeRemaining == 0) || (fadeRemaining > leftVolume - targetLeftVol)) {
                fadeRemaining = leftVolume - targetLeftVol;
            }
        } else {
            leftVolumeDelta = 0;
        }
        if (rightVolume < targetRightVol) {
            rightVolumeDelta = 1;
            if ((fadeRemaining == 0) || (fadeRemaining > targetRightVol - rightVolume)) {
                fadeRemaining = targetRightVol - rightVolume;
            }
        } else if (rightVolume > targetRightVol) {
            rightVolumeDelta = -1;
            if ((fadeRemaining == 0) || (fadeRemaining > rightVolume - targetRightVol)) {
                fadeRemaining = rightVolume - targetRightVol;
            }
        } else {
            rightVolumeDelta = 0;
        }
        return false;
    } else if (volume == INT32_MIN) {
        volume = 0;
        currentVolume = leftVolume = rightVolume = 0;
        unlink();
        return true;
    } else {
        recalculateChannelVolumes();
        return false;
    }
}

void SoundPcmStream::fadeOutAndRelease(int duration) {
    JSYNCHRONIZED(monitor);
    if (duration == 0) {
        resetVolume();
        unlink();
    } else if (leftVolume == 0 && rightVolume == 0) {
        fadeRemaining = 0;
        volume = 0;
        currentVolume = 0;
        unlink();
    } else {
        int maxDuration = -currentVolume;
        if (currentVolume > maxDuration) {
            maxDuration = currentVolume;
        }
        if (-leftVolume > maxDuration) {
            maxDuration = -leftVolume;
        }
        if (leftVolume > maxDuration) {
            maxDuration = leftVolume;
        }
        if (-rightVolume > maxDuration) {
            maxDuration = -rightVolume;
        }
        if (rightVolume > maxDuration) {
            maxDuration = rightVolume;
        }
        if (duration > maxDuration) {
            duration = maxDuration;
        }
        fadeRemaining = duration;
        volume = INT32_MIN;
        volumeDelta = jvm::idiv(-currentVolume, duration);
        leftVolumeDelta = jvm::idiv(-leftVolume, duration);
        rightVolumeDelta = jvm::idiv(-rightVolume, duration);
    }
}

int SoundPcmStream::readForward(jvm::JArray<int> output, int outPos, int sampleEnd, int maxOutPos, int boundarySample) {
    while (true) {
        if (fadeRemaining > 0) {
            int fadeEnd = outPos + fadeRemaining;
            if (fadeEnd > maxOutPos) {
                fadeEnd = maxOutPos;
            }
            fadeRemaining += outPos;
            if (sampleRate == 256 && (samplePosition & 0xFF) == 0) {
                if (AudioChannel::stereo) {
                    outPos = mixForwardStereoFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, leftVolumeDelta, rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                } else {
                    outPos = mixForwardMonoFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                }
            } else if (AudioChannel::stereo) {
                outPos = mixForwardStereoResampledFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, leftVolumeDelta, rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
            } else {
                outPos = mixForwardMonoResampledFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
            }
            fadeRemaining -= outPos;
            if (fadeRemaining != 0) {
                return outPos;
            }
            if (!applyVolumeTransition()) {
                continue;
            }
            return maxOutPos;
        }
        if (sampleRate == 256 && (samplePosition & 0xFF) == 0) {
            if (AudioChannel::stereo) {
                return mixForwardStereo((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
            }
            return mixForwardMono((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
        }
        if (AudioChannel::stereo) {
            return mixForwardStereoResampled((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
        }
        return mixForwardMonoResampled((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
    }
}

void SoundPcmStream::setVolume(int volume) {
    JSYNCHRONIZED(monitor);
    setVolumeAndPan(volume << 6, getPan());
}

int SoundPcmStream::getEffectiveVolume() {
    int effectiveVol = (currentVolume * 3) >> 6;
    effectiveVol = (effectiveVol ^ (effectiveVol >> 31)) + (jvm::iushr(effectiveVol, 31));
    if (loopCount == 0) {
        effectiveVol -= jvm::idiv(effectiveVol * samplePosition, ((jvm::jcast<PcmSound>(sound))->samples.length() << 8));
    } else if (loopCount >= 0) {
        effectiveVol -= jvm::idiv(effectiveVol * start, (jvm::jcast<PcmSound>(sound))->samples.length());
    }
    return effectiveVol > 255 ? 255 : effectiveVol;
}

int SoundPcmStream::getActiveChannelCount() {
    return volume == 0 && fadeRemaining == 0 ? 0 : 1;
}

int SoundPcmStream::getVolume() {
    JSYNCHRONIZED(monitor);
    return volume == INT32_MIN ? 0 : volume;
}

void SoundPcmStream::skip(int length) {
    JSYNCHRONIZED(monitor);
    if (fadeRemaining > 0) {
        if (length >= fadeRemaining) {
            if (volume == INT32_MIN) {
                volume = 0;
                currentVolume = leftVolume = rightVolume = 0;
                unlink();
                length = fadeRemaining;
            }
            fadeRemaining = 0;
            recalculateChannelVolumes();
        } else {
            currentVolume += volumeDelta * length;
            leftVolume += leftVolumeDelta * length;
            rightVolume += rightVolumeDelta * length;
            fadeRemaining -= length;
        }
    }
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->sound);
    int loopStart = start << 8;
    int loopEnd = end << 8;
    int sampleLength = sound->samples.length() << 8;
    int loopLength = loopEnd - loopStart;
    if (loopLength <= 0) {
        loopCount = 0;
    }
    if (samplePosition < 0) {
        if (sampleRate <= 0) {
            cancelTransition();
            unlink();
            return;
        }
        samplePosition = 0;
    }
    if (samplePosition >= sampleLength) {
        if (sampleRate >= 0) {
            cancelTransition();
            unlink();
            return;
        }
        samplePosition = sampleLength - 1;
    }
    samplePosition += sampleRate * length;
    if (loopCount >= 0) {
        if (loopCount > 0) {
            if (pingPongLoop) {
                {
                    if (sampleRate < 0) {
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        samplePosition = loopStart + loopStart - samplePosition - 1;
                        sampleRate = -sampleRate;
                        if (--loopCount == 0) {
                            goto loopDone_break1;
                        }
                    }
                    do {
                        if (samplePosition < loopEnd) {
                            return;
                        }
                        samplePosition = loopEnd + loopEnd - samplePosition - 1;
                        sampleRate = -sampleRate;
                        if (--loopCount == 0) {
                            break;
                        }
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        samplePosition = loopStart + loopStart - samplePosition - 1;
                        sampleRate = -sampleRate;
                    } while (--loopCount != 0);
                }
                loopDone_break1:;
            } else {
                {
                    int loopSkips = 0;
                    if (sampleRate < 0) {
                        if (samplePosition >= loopStart) {
                            return;
                        }
                        loopSkips = jvm::idiv((loopEnd - samplePosition - 1), loopLength);
                        if (loopSkips >= loopCount) {
                            samplePosition += loopLength * loopCount;
                            loopCount = 0;
                            goto loopDone_break2;
                        }
                        samplePosition += loopLength * loopSkips;
                        loopCount -= loopSkips;
                    } else if (samplePosition >= loopEnd) {
                        loopSkips = jvm::idiv((samplePosition - loopStart), loopLength);
                        if (loopSkips >= loopCount) {
                            samplePosition -= loopLength * loopCount;
                            loopCount = 0;
                            goto loopDone_break2;
                        }
                        samplePosition -= loopLength * loopSkips;
                        loopCount -= loopSkips;
                    } else {
                        return;
                    }
                    return;
                }
                loopDone_break2:;
            }
        }
        if (sampleRate < 0) {
            if (samplePosition < 0) {
                samplePosition = -1;
                cancelTransition();
                unlink();
            }
        } else if (samplePosition >= sampleLength) {
            samplePosition = sampleLength;
            cancelTransition();
            unlink();
        }
    } else if (pingPongLoop) {
        if (sampleRate < 0) {
            if (samplePosition >= loopStart) {
                return;
            }
            samplePosition = loopStart + loopStart - samplePosition - 1;
            sampleRate = -sampleRate;
        }
        while (samplePosition >= loopEnd) {
            samplePosition = loopEnd + loopEnd - samplePosition - 1;
            sampleRate = -sampleRate;
            if (samplePosition >= loopStart) {
                return;
            }
            samplePosition = loopStart + loopStart - samplePosition - 1;
            sampleRate = -sampleRate;
        }
    } else if (sampleRate < 0) {
        if (samplePosition >= loopStart) {
            return;
        }
        samplePosition = loopEnd - jvm::irem((loopEnd - 1 - samplePosition), loopLength) - 1;
    } else if (samplePosition >= loopEnd) {
        samplePosition = loopStart + jvm::irem((samplePosition - loopStart), loopLength);
    } else {
        return;
    }
}

void SoundPcmStream::setLoops(int loops) {
    JSYNCHRONIZED(monitor);
    loopCount = loops;
}

void SoundPcmStream::resetVolume() {
    JSYNCHRONIZED(monitor);
    setVolumeAndPan(0, getPan());
}

void SoundPcmStream::fadeToVolume(int volume, int pan) {
    JSYNCHRONIZED(monitor);
    fadeToVolumeAndPan(volume, pan, getPan());
}

jvm::Ref<PcmStream> SoundPcmStream::firstSubStream() {
    return jvm::Ref<PcmStream>();
}

void SoundPcmStream::setSamplePosition(int position) {
    JSYNCHRONIZED(monitor);
    int maxPosition = (jvm::jcast<PcmSound>(sound))->samples.length() << 8;
    if (position < -1) {
        position = -1;
    }
    if (position > maxPosition) {
        position = maxPosition;
    }
    samplePosition = position;
}

int SoundPcmStream::readBackward(jvm::JArray<int> output, int outPos, int sampleEnd, int maxOutPos, int boundarySample) {
    while (true) {
        if (fadeRemaining > 0) {
            int fadeEnd = outPos + fadeRemaining;
            if (fadeEnd > maxOutPos) {
                fadeEnd = maxOutPos;
            }
            fadeRemaining += outPos;
            if (sampleRate == -256 && (samplePosition & 0xFF) == 0) {
                if (AudioChannel::stereo) {
                    outPos = mixBackwardStereoFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, leftVolumeDelta, rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                } else {
                    outPos = mixBackwardMonoFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                }
            } else if (AudioChannel::stereo) {
                outPos = mixBackwardStereoResampledFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, leftVolumeDelta, rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
            } else {
                outPos = mixBackwardMonoResampledFading((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
            }
            fadeRemaining -= outPos;
            if (fadeRemaining != 0) {
                return outPos;
            }
            if (!applyVolumeTransition()) {
                continue;
            }
            return maxOutPos;
        }
        if (sampleRate == -256 && (samplePosition & 0xFF) == 0) {
            if (AudioChannel::stereo) {
                return mixBackwardStereo((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
            }
            return mixBackwardMono((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
        }
        if (AudioChannel::stereo) {
            return mixBackwardStereoResampled((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, leftVolume, rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
        }
        return mixBackwardMonoResampled((jvm::jcast<PcmSound>(sound))->samples, output, samplePosition, outPos, currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), sampleRate, boundarySample);
    }
}

int SoundPcmStream::getAbsoluteRate() {
    JSYNCHRONIZED(monitor);
    return sampleRate < 0 ? -sampleRate : sampleRate;
}

void SoundPcmStream::cancelTransition() {
    if (fadeRemaining == 0) {
        return;
    }
    if (volume == INT32_MIN) {
        volume = 0;
    }
    fadeRemaining = 0;
    recalculateChannelVolumes();
}

void SoundPcmStream::setVolumeAndPan(int volume, int pan) {
    JSYNCHRONIZED(monitor);
    this->volume = volume;
    this->pan = pan;
    fadeRemaining = 0;
    recalculateChannelVolumes();
}

void SoundPcmStream::reverseDirection() {
    JSYNCHRONIZED(monitor);
    sampleRate = (sampleRate ^ (sampleRate >> 31)) + (jvm::iushr(sampleRate, 31));
    sampleRate = -sampleRate;
}

void SoundPcmStream::setRate(int rate) {
    JSYNCHRONIZED(monitor);
    if (sampleRate < 0) {
        sampleRate = -rate;
    } else {
        sampleRate = rate;
    }
}

bool SoundPcmStream::isOutOfBounds() {
    return (samplePosition < 0) || (samplePosition >= (jvm::jcast<PcmSound>(sound))->samples.length() << 8);
}

bool SoundPcmStream::isTransitioning() {
    return fadeRemaining != 0;
}

void SoundPcmStream::recalculateChannelVolumes() {
    currentVolume = volume;
    leftVolume = calculateLeftVolume(volume, pan);
    rightVolume = calculateRightVolume(volume, pan);
}

void SoundPcmStream::fadeToVolumeAndPan(int duration, int targetVolume, int targetPan) {
    JSYNCHRONIZED(monitor);
    if (duration == 0) {
        setVolumeAndPan(targetVolume, targetPan);
        return;
    }
    int targetRight = calculateLeftVolume(targetVolume, targetPan);
    int targetLeft = calculateRightVolume(targetVolume, targetPan);
    if (leftVolume == targetRight && rightVolume == targetLeft) {
        fadeRemaining = 0;
        return;
    }
    int maxDelta = targetVolume - currentVolume;
    if (currentVolume - targetVolume > maxDelta) {
        maxDelta = currentVolume - targetVolume;
    }
    if (targetRight - leftVolume > maxDelta) {
        maxDelta = targetRight - leftVolume;
    }
    if (leftVolume - targetRight > maxDelta) {
        maxDelta = leftVolume - targetRight;
    }
    if (targetLeft - rightVolume > maxDelta) {
        maxDelta = targetLeft - rightVolume;
    }
    if (rightVolume - targetLeft > maxDelta) {
        maxDelta = rightVolume - targetLeft;
    }
    if (duration > maxDelta) {
        duration = maxDelta;
    }
    fadeRemaining = duration;
    volume = targetVolume;
    pan = targetPan;
    volumeDelta = jvm::idiv((targetVolume - currentVolume), duration);
    leftVolumeDelta = jvm::idiv((targetRight - leftVolume), duration);
    rightVolumeDelta = jvm::idiv((targetLeft - rightVolume), duration);
}

int SoundPcmStream::getPan() {
    JSYNCHRONIZED(monitor);
    return pan < 0 ? -1 : pan;
}

jvm::Ref<PcmStream> SoundPcmStream::nextSubStream() {
    return jvm::Ref<PcmStream>();
}

} // namespace rt4
