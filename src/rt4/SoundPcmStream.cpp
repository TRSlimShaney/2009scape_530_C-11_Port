// rt4/SoundPcmStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SoundPcmStream --------------------------------------------------------

// client!b.<init> (Lclient!kj;II)V
SoundPcmStream::SoundPcmStream(jvm::Ref<PcmSound> sound, jint sampleRate, jint volume) {
    this->sound = sound;
    this->start = sound->start;
    this->end = sound->end;
    this->pingPongLoop = sound->pingPongLoop;
    this->sampleRate = sampleRate;
    this->volume = volume;
    this->pan = 8192;
    this->samplePosition = 0;
    this->recalculateChannelVolumes();
}

// client!b.<init> (Lclient!kj;III)V
SoundPcmStream::SoundPcmStream(jvm::Ref<PcmSound> sound, jint sampleRate, jint volume, jint pan) {
    this->sound = sound;
    this->start = sound->start;
    this->end = sound->end;
    this->pingPongLoop = sound->pingPongLoop;
    this->sampleRate = sampleRate;
    this->volume = volume;
    this->pan = pan;
    this->samplePosition = 0;
    this->recalculateChannelVolumes();
}

SoundPcmStream::~SoundPcmStream() {
}

// client!b.a (Lclient!kj;II)Lclient!b;
jvm::Ref<SoundPcmStream> SoundPcmStream::create(jvm::Ref<PcmSound> sound, jint volume) {
    return (sound->samples == nullptr) || (sound->samples.length() == 0) ? jvm::Ref<SoundPcmStream>() : jvm::jnew<SoundPcmStream>(sound, (jint)(jvm::ldiv((jlong)sound->rate * INT64_C(256) * (jlong)100, (AudioChannel::sampleRate * INT64_C(100)))), volume << 6);
}

// client!b.a (I[B[IIIIIIIILclient!b;)I
jint SoundPcmStream::mixForwardStereo(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    jint scaledLeftVol = leftVol << 2;
    jint scaledRightVol = rightVol << 2;
    jint limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    jbyte sample = 0;
    jint outIdx = 0;
    while (outPos < limit) {
        jint sampleIdx1 = samplePos + 1;
        sample = samples[samplePos];
        outIdx = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        jint outIdx2 = outIdx + 1;
        output[outIdx] += sample * scaledRightVol;
        jint sampleIdx2 = sampleIdx1 + 1;
        jbyte sample2 = samples[sampleIdx1];
        jint outIdx3 = outIdx2 + 1;
        output[outIdx2] += sample2 * scaledLeftVol;
        jint outIdx4 = outIdx3 + 1;
        output[outIdx3] += sample2 * scaledRightVol;
        jint sampleIdx3 = sampleIdx2 + 1;
        jbyte sample3 = samples[sampleIdx2];
        jint outIdx5 = outIdx4 + 1;
        output[outIdx4] += sample3 * scaledLeftVol;
        jint outIdx6 = outIdx5 + 1;
        output[outIdx5] += sample3 * scaledRightVol;
        samplePos = sampleIdx3 + 1;
        jbyte sample4 = samples[sampleIdx3];
        jint outIdx7 = outIdx6 + 1;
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

// client!b.a (II[B[IIIIIIIIIILclient!b;II)I
jint SoundPcmStream::mixForwardStereoResampledFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint leftVolDelta, jint rightVolDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    stream->currentVolume -= stream->volumeDelta * outPos;
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    jbyte sample = 0;
    jint outIdxR = 0;
    jint interpolated = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        interpolated = (sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        jint rightIdx = outIdxR;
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

// client!b.a (II[B[IIIIIIIILclient!b;II)I
jint SoundPcmStream::mixForwardMonoResampledFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint volDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    stream->leftVolume -= stream->leftVolumeDelta * outPos;
    stream->rightVolume -= stream->rightVolumeDelta * outPos;
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    jbyte sample = 0;
    jint outIdx = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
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

// client!b.a (II[B[IIIIIIILclient!b;II)I
jint SoundPcmStream::mixBackwardMonoResampled(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    jint outIdx = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        jbyte sample = samples[sampleIdx - 1];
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

// client!b.a ([B[IIIIIIILclient!b;)I
jint SoundPcmStream::mixForwardMono(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    jint scaledVol = vol << 2;
    jint limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    limit -= 3;
    jint outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        jint curOut = output[outIdx];
        jint sampleIdx1 = samplePos + 1;
        output[outIdx] = curOut + samples[samplePos] * scaledVol;
        jint outIdx2 = outPos++;
        jint curOut3 = output[outIdx2];
        jint sampleIdx3 = sampleIdx1 + 1;
        output[outIdx2] = curOut3 + samples[sampleIdx1] * scaledVol;
        jint outIdx4 = outPos++;
        jint curOut5 = output[outIdx4];
        jint sampleIdx5 = sampleIdx3 + 1;
        output[outIdx4] = curOut5 + samples[sampleIdx3] * scaledVol;
        jint outIdx6 = outPos++;
        jint curOut7 = output[outIdx6];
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

// client!b.a (I[B[IIIIIIIIIILclient!b;)I
jint SoundPcmStream::mixForwardStereoFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint leftVolDelta, jint rightVolDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    leftVol <<= 2;
    rightVol <<= 2;
    jint scaledLeftVolDelta = leftVolDelta << 2;
    jint scaledRightVolDelta = rightVolDelta << 2;
    jint limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->currentVolume += stream->volumeDelta * (limit - outPos);
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    jbyte sample = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx1 = samplePos + 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        jint nextLeftVol = leftVol + scaledLeftVolDelta;
        jint outIdxL2 = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        jint nextRightVol = rightVol + scaledRightVolDelta;
        jint sampleIdx2 = sampleIdx1 + 1;
        jbyte sampleIdx3 = samples[sampleIdx1];
        jint outIdxR2 = outIdxL2 + 1;
        output[outIdxL2] += sampleIdx3 * nextLeftVol;
        jint nextLeftVol3 = nextLeftVol + scaledLeftVolDelta;
        jint outIdxL4 = outIdxR2 + 1;
        output[outIdxR2] += sampleIdx3 * nextRightVol;
        jint nextRightVol3 = nextRightVol + scaledRightVolDelta;
        jint sampleIdx4 = sampleIdx2 + 1;
        jbyte sampleIdx5 = samples[sampleIdx2];
        jint outIdxR4 = outIdxL4 + 1;
        output[outIdxL4] += sampleIdx5 * nextLeftVol3;
        jint nextLeftVol5 = nextLeftVol3 + scaledLeftVolDelta;
        jint outIdxL6 = outIdxR4 + 1;
        output[outIdxR4] += sampleIdx5 * nextRightVol3;
        jint nextRightVol5 = nextRightVol3 + scaledRightVolDelta;
        samplePos = sampleIdx4 + 1;
        jbyte sample5 = samples[sampleIdx4];
        jint outIdxR6 = outIdxL6 + 1;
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

// client!b.a ([B[IIIIIIIILclient!b;)I
jint SoundPcmStream::mixBackwardMonoFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint volDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    vol <<= 2;
    jint scaledVolDelta = volDelta << 2;
    jint limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->leftVolume += stream->leftVolumeDelta * (limit - outPos);
    stream->rightVolume += stream->rightVolumeDelta * (limit - outPos);
    limit -= 3;
    jint outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        jint curOut = output[outIdx];
        jint sampleIdx1 = samplePos - 1;
        output[outIdx] = curOut + samples[samplePos] * vol;
        jint nextVol2 = vol + scaledVolDelta;
        jint outIdx2 = outPos++;
        jint curOut2 = output[outIdx2];
        jint sampleIdx2 = sampleIdx1 - 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * nextVol2;
        jint nextVol4 = nextVol2 + scaledVolDelta;
        jint outIdx3 = outPos++;
        jint curOut3 = output[outIdx3];
        jint sampleIdx3 = sampleIdx2 - 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * nextVol4;
        jint nextVol6 = nextVol4 + scaledVolDelta;
        jint outIdx4 = outPos++;
        jint curOut4 = output[outIdx4];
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

// client!b.b ([B[IIIIIIIILclient!b;)I
jint SoundPcmStream::mixForwardMonoFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint volDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    vol <<= 2;
    jint scaledVolDelta = volDelta << 2;
    jint limit = 0;
    if ((limit = outPos + endSampleIdx - samplePos) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->leftVolume += stream->leftVolumeDelta * (limit - outPos);
    stream->rightVolume += stream->rightVolumeDelta * (limit - outPos);
    limit -= 3;
    jint outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        jint curOut = output[outIdx];
        jint sampleIdx1 = samplePos + 1;
        output[outIdx] = curOut + samples[samplePos] * vol;
        jint nextVol = vol + scaledVolDelta;
        jint outIdx2 = outPos++;
        jint curOut2 = output[outIdx2];
        jint sampleIdx2 = sampleIdx1 + 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * nextVol;
        jint nextVol2 = nextVol + scaledVolDelta;
        jint outIdx3 = outPos++;
        jint curOut3 = output[outIdx3];
        jint sampleIdx3 = sampleIdx2 + 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * nextVol2;
        jint nextVol3 = nextVol2 + scaledVolDelta;
        jint outIdx4 = outPos++;
        jint curOut4 = output[outIdx4];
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

// client!b.a (Lclient!kj;III)Lclient!b;
jvm::Ref<SoundPcmStream> SoundPcmStream::create(jvm::Ref<PcmSound> sound, jint sampleRate, jint volume, jint pan) {
    return (sound->samples == nullptr) || (sound->samples.length() == 0) ? jvm::Ref<SoundPcmStream>() : jvm::jnew<SoundPcmStream>(sound, sampleRate, volume, pan);
}

// client!b.b (II[B[IIIIIIIILclient!b;II)I
jint SoundPcmStream::mixForwardStereoResampled(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    jbyte sample = 0;
    jint outIdxR = 0;
    jint interpolated = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        sample = samples[sampleIdx];
        interpolated = (sample << 8) + (samples[sampleIdx + 1] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        jint rightIdx = outIdxR;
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

// client!b.b (II[B[IIIIIIILclient!b;II)I
jint SoundPcmStream::mixForwardMonoResampled(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate - samplePos - 257), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    jbyte sample = 0;
    jint outIdx = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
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

// client!b.e (II)I
jint SoundPcmStream::calculateRightVolume(jint volume, jint pan) {
    return pan < 0 ? -volume : jvm::d2i(((jdouble)volume * std::sqrt((jdouble)pan * 1.220703125E-4) + 0.5));
}

// client!b.d (II)I
jint SoundPcmStream::calculateLeftVolume(jint volume, jint pan) {
    return pan < 0 ? volume : jvm::d2i(((jdouble)volume * std::sqrt((jdouble)(16384 - pan) * 1.220703125E-4) + 0.5));
}

// client!b.d (II[B[IIIIIIIILclient!b;II)I
jint SoundPcmStream::mixBackwardStereoResampled(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    jint outIdxR = 0;
    jint interpolated = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        jbyte sample = samples[sampleIdx - 1];
        interpolated = (sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        jint rightIdx = outIdxR;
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

// client!b.b ([B[IIIIIIILclient!b;)I
jint SoundPcmStream::mixBackwardMono(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    jint scaledVol = vol << 2;
    jint limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    limit -= 3;
    jint outIdx = 0;
    while (outPos < limit) {
        outIdx = outPos++;
        jint curOut = output[outIdx];
        jint sampleIdx1 = samplePos - 1;
        output[outIdx] = curOut + samples[samplePos] * scaledVol;
        jint outIdx2 = outPos++;
        jint curOut2 = output[outIdx2];
        jint sampleIdx2 = sampleIdx1 - 1;
        output[outIdx2] = curOut2 + samples[sampleIdx1] * scaledVol;
        jint outIdx3 = outPos++;
        jint curOut3 = output[outIdx3];
        jint sampleIdx3 = sampleIdx2 - 1;
        output[outIdx3] = curOut3 + samples[sampleIdx2] * scaledVol;
        jint outIdx4 = outPos++;
        jint curOut4 = output[outIdx4];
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

// client!b.c (II[B[IIIIIIIILclient!b;II)I
jint SoundPcmStream::mixBackwardMonoResampledFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint vol, jint volDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    stream->leftVolume -= stream->leftVolumeDelta * outPos;
    stream->rightVolume -= stream->rightVolumeDelta * outPos;
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    jint outIdx = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        jbyte sample = samples[sampleIdx - 1];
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

// client!b.b (I[B[IIIIIIIILclient!b;)I
jint SoundPcmStream::mixBackwardStereo(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    jint scaledLeftVol = leftVol << 2;
    jint scaledRightVol = rightVol << 2;
    jint limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    jbyte sample = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx1 = samplePos - 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * scaledLeftVol;
        jint outIdxL2 = outIdxL + 1;
        output[outIdxL] += sample * scaledRightVol;
        jint sampleIdx2 = sampleIdx1 - 1;
        jbyte sample2 = samples[sampleIdx1];
        jint outIdxR = outIdxL2 + 1;
        output[outIdxL2] += sample2 * scaledLeftVol;
        jint outIdxR2 = outIdxR + 1;
        output[outIdxR] += sample2 * scaledRightVol;
        jint sampleIdx3 = sampleIdx2 - 1;
        jbyte sample3 = samples[sampleIdx2];
        jint outIdxL3 = outIdxR2 + 1;
        output[outIdxR2] += sample3 * scaledLeftVol;
        jint outIdxL4 = outIdxL3 + 1;
        output[outIdxL3] += sample3 * scaledRightVol;
        samplePos = sampleIdx3 - 1;
        jbyte sample4 = samples[sampleIdx3];
        jint outIdxR3 = outIdxL4 + 1;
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

// client!b.b (II[B[IIIIIIIIIILclient!b;II)I
jint SoundPcmStream::mixBackwardStereoResampledFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint leftVolDelta, jint rightVolDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream, jint rate, jint lastSample) {
    stream->currentVolume -= stream->volumeDelta * outPos;
    jint limit = 0;
    if ((rate == 0) || ((limit = outPos + jvm::idiv((sampleEnd + rate + 256 - samplePos), rate)) > maxOutPos)) {
        limit = maxOutPos;
    }
    outPos <<= 1;
    limit <<= 1;
    jint outIdxR = 0;
    jint interpolated = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx = samplePos >> 8;
        jbyte sample = samples[sampleIdx - 1];
        interpolated = (sample << 8) + (samples[sampleIdx] - sample) * (samplePos & 0xFF);
        outIdxL = outPos;
        outIdxR = outPos + 1;
        output[outIdxL] += (interpolated * leftVol) >> 6;
        leftVol += leftVolDelta;
        jint rightIdx = outIdxR;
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

// client!b.b (I[B[IIIIIIIIIILclient!b;)I
jint SoundPcmStream::mixBackwardStereoFading(jvm::JArray<jbyte> samples, jvm::JArray<jint> output, jint samplePos, jint outPos, jint leftVol, jint rightVol, jint leftVolDelta, jint rightVolDelta, jint maxOutPos, jint sampleEnd, jvm::Ref<SoundPcmStream> stream) {
    samplePos >>= 8;
    jint endSampleIdx = sampleEnd >> 8;
    leftVol <<= 2;
    rightVol <<= 2;
    jint scaledLeftVolDelta = leftVolDelta << 2;
    jint scaledRightVolDelta = rightVolDelta << 2;
    jint limit = 0;
    if ((limit = outPos + samplePos + 1 - endSampleIdx) > maxOutPos) {
        limit = maxOutPos;
    }
    stream->currentVolume += stream->volumeDelta * (limit - outPos);
    outPos <<= 1;
    limit <<= 1;
    limit -= 6;
    jbyte sample = 0;
    jint outIdxL = 0;
    while (outPos < limit) {
        jint sampleIdx1 = samplePos - 1;
        sample = samples[samplePos];
        outIdxL = outPos + 1;
        output[outPos] += sample * leftVol;
        jint nextLeftVol = leftVol + scaledLeftVolDelta;
        jint outIdxR = outIdxL + 1;
        output[outIdxL] += sample * rightVol;
        jint nextRightVol = rightVol + scaledRightVolDelta;
        jint sampleIdx2 = sampleIdx1 - 1;
        jbyte sample2 = samples[sampleIdx1];
        jint outIdxR2 = outIdxR + 1;
        output[outIdxR] += sample2 * nextLeftVol;
        jint nextLeftVol2 = nextLeftVol + scaledLeftVolDelta;
        jint outIdxL3 = outIdxR2 + 1;
        output[outIdxR2] += sample2 * nextRightVol;
        jint nextRightVol2 = nextRightVol + scaledRightVolDelta;
        jint sampleIdx3 = sampleIdx2 - 1;
        jbyte sample3 = samples[sampleIdx2];
        jint outIdxR3 = outIdxL3 + 1;
        output[outIdxL3] += sample3 * nextLeftVol2;
        jint nextLeftVol3 = nextLeftVol2 + scaledLeftVolDelta;
        jint outIdxL4 = outIdxR3 + 1;
        output[outIdxR3] += sample3 * nextRightVol2;
        jint nextRightVol3 = nextRightVol2 + scaledRightVolDelta;
        samplePos = sampleIdx3 - 1;
        jbyte sample5 = samples[sampleIdx3];
        jint outIdxR5 = outIdxL4 + 1;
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

// client!b.b ([III)V
void SoundPcmStream::read(jvm::JArray<jint> buffer, jint offset, jint length) {
    JSYNCHRONIZED(monitor);
    if (this->volume == 0 && this->fadeRemaining == 0) {
        this->skip(length);
        return;
    }
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->sound);
    jint loopStart = this->start << 8;
    jint loopEnd = this->end << 8;
    jint sampleLength = sound->samples.length() << 8;
    jint loopLength = loopEnd - loopStart;
    if (loopLength <= 0) {
        this->loopCount = 0;
    }
    jint pos = offset;
    jint endPos = length + offset;
    if (this->samplePosition < 0) {
        if (this->sampleRate <= 0) {
            this->cancelTransition();
            this->unlink();
            return;
        }
        this->samplePosition = 0;
    }
    if (this->samplePosition >= sampleLength) {
        if (this->sampleRate >= 0) {
            this->cancelTransition();
            this->unlink();
            return;
        }
        this->samplePosition = sampleLength - 1;
    }
    if (this->loopCount >= 0) {
        if (this->loopCount > 0) {
            if (this->pingPongLoop) {
                {
                    if (this->sampleRate < 0) {
                        pos = this->readBackward(buffer, offset, loopStart, endPos, (jint)sound->samples[this->start]);
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                        if (--this->loopCount == 0) {
                            goto loopDone_break1;
                        }
                    }
                    do {
                        pos = this->readForward(buffer, pos, loopEnd, endPos, (jint)sound->samples[this->end - 1]);
                        if (this->samplePosition < loopEnd) {
                            return;
                        }
                        this->samplePosition = loopEnd + loopEnd - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                        if (--this->loopCount == 0) {
                            break;
                        }
                        pos = this->readBackward(buffer, pos, loopStart, endPos, (jint)sound->samples[this->start]);
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                    } while (--this->loopCount != 0);
                }
                loopDone_break1:;
            } else {
                jint loopSkips = 0;
                if (this->sampleRate < 0) {
                    while (true) {
                        pos = this->readBackward(buffer, pos, loopStart, endPos, (jint)sound->samples[this->end - 1]);
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        loopSkips = jvm::idiv((loopEnd - this->samplePosition - 1), loopLength);
                        if (loopSkips >= this->loopCount) {
                            this->samplePosition += loopLength * this->loopCount;
                            this->loopCount = 0;
                            break;
                        }
                        this->samplePosition += loopLength * loopSkips;
                        this->loopCount -= loopSkips;
                    }
                } else {
                    while (true) {
                        pos = this->readForward(buffer, pos, loopEnd, endPos, (jint)sound->samples[this->start]);
                        if (this->samplePosition < loopEnd) {
                            return;
                        }
                        loopSkips = jvm::idiv((this->samplePosition - loopStart), loopLength);
                        if (loopSkips >= this->loopCount) {
                            this->samplePosition -= loopLength * this->loopCount;
                            this->loopCount = 0;
                            break;
                        }
                        this->samplePosition -= loopLength * loopSkips;
                        this->loopCount -= loopSkips;
                    }
                }
            }
        }
        if (this->sampleRate < 0) {
            this->readBackward(buffer, pos, 0, endPos, 0);
            if (this->samplePosition < 0) {
                this->samplePosition = -1;
                this->cancelTransition();
                this->unlink();
            }
        } else {
            this->readForward(buffer, pos, sampleLength, endPos, 0);
            if (this->samplePosition >= sampleLength) {
                this->samplePosition = sampleLength;
                this->cancelTransition();
                this->unlink();
            }
        }
    } else if (this->pingPongLoop) {
        if (this->sampleRate < 0) {
            pos = this->readBackward(buffer, offset, loopStart, endPos, (jint)sound->samples[this->start]);
            if (this->samplePosition >= loopStart) {
                return;
            }
            this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
        }
        while (true) {
            pos = this->readForward(buffer, pos, loopEnd, endPos, (jint)sound->samples[this->end - 1]);
            if (this->samplePosition < loopEnd) {
                return;
            }
            this->samplePosition = loopEnd + loopEnd - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
            pos = this->readBackward(buffer, pos, loopStart, endPos, (jint)sound->samples[this->start]);
            if (this->samplePosition >= loopStart) {
                return;
            }
            this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
        }
    } else if (this->sampleRate < 0) {
        while (true) {
            pos = this->readBackward(buffer, pos, loopStart, endPos, (jint)sound->samples[this->end - 1]);
            if (this->samplePosition >= loopStart) {
                return;
            }
            this->samplePosition = loopEnd - jvm::irem((loopEnd - 1 - this->samplePosition), loopLength) - 1;
        }
    } else {
        while (true) {
            pos = this->readForward(buffer, pos, loopEnd, endPos, (jint)sound->samples[this->start]);
            if (this->samplePosition < loopEnd) {
                return;
            }
            this->samplePosition = loopStart + jvm::irem((this->samplePosition - loopStart), loopLength);
        }
    }
}

// client!b.e ()Z
jboolean SoundPcmStream::applyVolumeTransition() {
    jint targetVolume = this->volume;
    jint targetLeftVol = 0;
    jint targetRightVol = 0;
    if (targetVolume == JINT_MIN) {
        targetRightVol = 0;
        targetLeftVol = 0;
        targetVolume = 0;
    } else {
        targetLeftVol = SoundPcmStream::calculateLeftVolume(targetVolume, this->pan);
        targetRightVol = SoundPcmStream::calculateRightVolume(targetVolume, this->pan);
    }
    if ((this->currentVolume != targetVolume) || (this->leftVolume != targetLeftVol) || (this->rightVolume != targetRightVol)) {
        if (this->currentVolume < targetVolume) {
            this->volumeDelta = 1;
            this->fadeRemaining = targetVolume - this->currentVolume;
        } else if (this->currentVolume > targetVolume) {
            this->volumeDelta = -1;
            this->fadeRemaining = this->currentVolume - targetVolume;
        } else {
            this->volumeDelta = 0;
        }
        if (this->leftVolume < targetLeftVol) {
            this->leftVolumeDelta = 1;
            if ((this->fadeRemaining == 0) || (this->fadeRemaining > targetLeftVol - this->leftVolume)) {
                this->fadeRemaining = targetLeftVol - this->leftVolume;
            }
        } else if (this->leftVolume > targetLeftVol) {
            this->leftVolumeDelta = -1;
            if ((this->fadeRemaining == 0) || (this->fadeRemaining > this->leftVolume - targetLeftVol)) {
                this->fadeRemaining = this->leftVolume - targetLeftVol;
            }
        } else {
            this->leftVolumeDelta = 0;
        }
        if (this->rightVolume < targetRightVol) {
            this->rightVolumeDelta = 1;
            if ((this->fadeRemaining == 0) || (this->fadeRemaining > targetRightVol - this->rightVolume)) {
                this->fadeRemaining = targetRightVol - this->rightVolume;
            }
        } else if (this->rightVolume > targetRightVol) {
            this->rightVolumeDelta = -1;
            if ((this->fadeRemaining == 0) || (this->fadeRemaining > this->rightVolume - targetRightVol)) {
                this->fadeRemaining = this->rightVolume - targetRightVol;
            }
        } else {
            this->rightVolumeDelta = 0;
        }
        return false;
    } else if (this->volume == JINT_MIN) {
        this->volume = 0;
        this->currentVolume = this->leftVolume = this->rightVolume = 0;
        this->unlink();
        return true;
    } else {
        this->recalculateChannelVolumes();
        return false;
    }
}

// client!b.d (I)V
void SoundPcmStream::fadeOutAndRelease(jint duration) {
    JSYNCHRONIZED(monitor);
    if (duration == 0) {
        this->resetVolume();
        this->unlink();
    } else if (this->leftVolume == 0 && this->rightVolume == 0) {
        this->fadeRemaining = 0;
        this->volume = 0;
        this->currentVolume = 0;
        this->unlink();
    } else {
        jint maxDuration = -this->currentVolume;
        if (this->currentVolume > maxDuration) {
            maxDuration = this->currentVolume;
        }
        if (-this->leftVolume > maxDuration) {
            maxDuration = -this->leftVolume;
        }
        if (this->leftVolume > maxDuration) {
            maxDuration = this->leftVolume;
        }
        if (-this->rightVolume > maxDuration) {
            maxDuration = -this->rightVolume;
        }
        if (this->rightVolume > maxDuration) {
            maxDuration = this->rightVolume;
        }
        if (duration > maxDuration) {
            duration = maxDuration;
        }
        this->fadeRemaining = duration;
        this->volume = JINT_MIN;
        this->volumeDelta = jvm::idiv(-this->currentVolume, duration);
        this->leftVolumeDelta = jvm::idiv(-this->leftVolume, duration);
        this->rightVolumeDelta = jvm::idiv(-this->rightVolume, duration);
    }
}

// client!b.a ([IIIII)I
jint SoundPcmStream::readForward(jvm::JArray<jint> output, jint outPos, jint sampleEnd, jint maxOutPos, jint boundarySample) {
    while (true) {
        if (this->fadeRemaining > 0) {
            jint fadeEnd = outPos + this->fadeRemaining;
            if (fadeEnd > maxOutPos) {
                fadeEnd = maxOutPos;
            }
            this->fadeRemaining += outPos;
            if (this->sampleRate == 256 && (this->samplePosition & 0xFF) == 0) {
                if (AudioChannel::stereo) {
                    outPos = SoundPcmStream::mixForwardStereoFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, this->leftVolumeDelta, this->rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                } else {
                    outPos = SoundPcmStream::mixForwardMonoFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, this->volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                }
            } else if (AudioChannel::stereo) {
                outPos = SoundPcmStream::mixForwardStereoResampledFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, this->leftVolumeDelta, this->rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
            } else {
                outPos = SoundPcmStream::mixForwardMonoResampledFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, this->volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
            }
            this->fadeRemaining -= outPos;
            if (this->fadeRemaining != 0) {
                return outPos;
            }
            if (!this->applyVolumeTransition()) {
                continue;
            }
            return maxOutPos;
        }
        if (this->sampleRate == 256 && (this->samplePosition & 0xFF) == 0) {
            if (AudioChannel::stereo) {
                return SoundPcmStream::mixForwardStereo((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
            }
            return SoundPcmStream::mixForwardMono((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
        }
        if (AudioChannel::stereo) {
            return SoundPcmStream::mixForwardStereoResampled((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
        }
        return SoundPcmStream::mixForwardMonoResampled((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
    }
}

// client!b.e (I)V
void SoundPcmStream::setVolume(jint volume) {
    JSYNCHRONIZED(monitor);
    this->setVolumeAndPan(volume << 6, this->getPan());
}

// client!b.c ()I
jint SoundPcmStream::getEffectiveVolume() {
    jint effectiveVol = (this->currentVolume * 3) >> 6;
    effectiveVol = (effectiveVol ^ (effectiveVol >> 31)) + (jvm::iushr(effectiveVol, 31));
    if (this->loopCount == 0) {
        effectiveVol -= jvm::idiv(effectiveVol * this->samplePosition, ((jvm::jcast<PcmSound>(this->sound))->samples.length() << 8));
    } else if (this->loopCount >= 0) {
        effectiveVol -= jvm::idiv(effectiveVol * this->start, (jvm::jcast<PcmSound>(this->sound))->samples.length());
    }
    return effectiveVol > 255 ? 255 : effectiveVol;
}

// client!b.a ()I
jint SoundPcmStream::getActiveChannelCount() {
    return this->volume == 0 && this->fadeRemaining == 0 ? 0 : 1;
}

// client!b.f ()I
jint SoundPcmStream::getVolume() {
    JSYNCHRONIZED(monitor);
    return this->volume == JINT_MIN ? 0 : this->volume;
}

// client!b.c (I)V
void SoundPcmStream::skip(jint length) {
    JSYNCHRONIZED(monitor);
    if (this->fadeRemaining > 0) {
        if (length >= this->fadeRemaining) {
            if (this->volume == JINT_MIN) {
                this->volume = 0;
                this->currentVolume = this->leftVolume = this->rightVolume = 0;
                this->unlink();
                length = this->fadeRemaining;
            }
            this->fadeRemaining = 0;
            this->recalculateChannelVolumes();
        } else {
            this->currentVolume += this->volumeDelta * length;
            this->leftVolume += this->leftVolumeDelta * length;
            this->rightVolume += this->rightVolumeDelta * length;
            this->fadeRemaining -= length;
        }
    }
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->sound);
    jint loopStart = this->start << 8;
    jint loopEnd = this->end << 8;
    jint sampleLength = sound->samples.length() << 8;
    jint loopLength = loopEnd - loopStart;
    if (loopLength <= 0) {
        this->loopCount = 0;
    }
    if (this->samplePosition < 0) {
        if (this->sampleRate <= 0) {
            this->cancelTransition();
            this->unlink();
            return;
        }
        this->samplePosition = 0;
    }
    if (this->samplePosition >= sampleLength) {
        if (this->sampleRate >= 0) {
            this->cancelTransition();
            this->unlink();
            return;
        }
        this->samplePosition = sampleLength - 1;
    }
    this->samplePosition += this->sampleRate * length;
    if (this->loopCount >= 0) {
        if (this->loopCount > 0) {
            if (this->pingPongLoop) {
                {
                    if (this->sampleRate < 0) {
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                        if (--this->loopCount == 0) {
                            goto loopDone_break1;
                        }
                    }
                    do {
                        if (this->samplePosition < loopEnd) {
                            return;
                        }
                        this->samplePosition = loopEnd + loopEnd - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                        if (--this->loopCount == 0) {
                            break;
                        }
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
                        this->sampleRate = -this->sampleRate;
                    } while (--this->loopCount != 0);
                }
                loopDone_break1:;
            } else {
                {
                    jint loopSkips = 0;
                    if (this->sampleRate < 0) {
                        if (this->samplePosition >= loopStart) {
                            return;
                        }
                        loopSkips = jvm::idiv((loopEnd - this->samplePosition - 1), loopLength);
                        if (loopSkips >= this->loopCount) {
                            this->samplePosition += loopLength * this->loopCount;
                            this->loopCount = 0;
                            goto loopDone_break2;
                        }
                        this->samplePosition += loopLength * loopSkips;
                        this->loopCount -= loopSkips;
                    } else if (this->samplePosition >= loopEnd) {
                        loopSkips = jvm::idiv((this->samplePosition - loopStart), loopLength);
                        if (loopSkips >= this->loopCount) {
                            this->samplePosition -= loopLength * this->loopCount;
                            this->loopCount = 0;
                            goto loopDone_break2;
                        }
                        this->samplePosition -= loopLength * loopSkips;
                        this->loopCount -= loopSkips;
                    } else {
                        return;
                    }
                    return;
                }
                loopDone_break2:;
            }
        }
        if (this->sampleRate < 0) {
            if (this->samplePosition < 0) {
                this->samplePosition = -1;
                this->cancelTransition();
                this->unlink();
            }
        } else if (this->samplePosition >= sampleLength) {
            this->samplePosition = sampleLength;
            this->cancelTransition();
            this->unlink();
        }
    } else if (this->pingPongLoop) {
        if (this->sampleRate < 0) {
            if (this->samplePosition >= loopStart) {
                return;
            }
            this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
        }
        while (this->samplePosition >= loopEnd) {
            this->samplePosition = loopEnd + loopEnd - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
            if (this->samplePosition >= loopStart) {
                return;
            }
            this->samplePosition = loopStart + loopStart - this->samplePosition - 1;
            this->sampleRate = -this->sampleRate;
        }
    } else if (this->sampleRate < 0) {
        if (this->samplePosition >= loopStart) {
            return;
        }
        this->samplePosition = loopEnd - jvm::irem((loopEnd - 1 - this->samplePosition), loopLength) - 1;
    } else if (this->samplePosition >= loopEnd) {
        this->samplePosition = loopStart + jvm::irem((this->samplePosition - loopStart), loopLength);
    } else {
        return;
    }
}

// client!b.f (I)V
void SoundPcmStream::setLoops(jint loops) {
    JSYNCHRONIZED(monitor);
    this->loopCount = loops;
}

// client!b.g (I)V
void SoundPcmStream::resetVolume() {
    JSYNCHRONIZED(monitor);
    this->setVolumeAndPan(0, this->getPan());
}

// client!b.b (II)V
void SoundPcmStream::fadeToVolume(jint volume, jint pan) {
    JSYNCHRONIZED(monitor);
    this->fadeToVolumeAndPan(volume, pan, this->getPan());
}

// client!b.b ()Lclient!qb;
jvm::Ref<PcmStream> SoundPcmStream::firstSubStream() {
    return jvm::Ref<PcmStream>();
}

// client!b.h (I)V
void SoundPcmStream::setSamplePosition(jint position) {
    JSYNCHRONIZED(monitor);
    jint maxPosition = (jvm::jcast<PcmSound>(this->sound))->samples.length() << 8;
    if (position < -1) {
        position = -1;
    }
    if (position > maxPosition) {
        position = maxPosition;
    }
    this->samplePosition = position;
}

// client!b.b ([IIIII)I
jint SoundPcmStream::readBackward(jvm::JArray<jint> output, jint outPos, jint sampleEnd, jint maxOutPos, jint boundarySample) {
    while (true) {
        if (this->fadeRemaining > 0) {
            jint fadeEnd = outPos + this->fadeRemaining;
            if (fadeEnd > maxOutPos) {
                fadeEnd = maxOutPos;
            }
            this->fadeRemaining += outPos;
            if (this->sampleRate == -256 && (this->samplePosition & 0xFF) == 0) {
                if (AudioChannel::stereo) {
                    outPos = SoundPcmStream::mixBackwardStereoFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, this->leftVolumeDelta, this->rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                } else {
                    outPos = SoundPcmStream::mixBackwardMonoFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, this->volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this));
                }
            } else if (AudioChannel::stereo) {
                outPos = SoundPcmStream::mixBackwardStereoResampledFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, this->leftVolumeDelta, this->rightVolumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
            } else {
                outPos = SoundPcmStream::mixBackwardMonoResampledFading((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, this->volumeDelta, fadeEnd, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
            }
            this->fadeRemaining -= outPos;
            if (this->fadeRemaining != 0) {
                return outPos;
            }
            if (!this->applyVolumeTransition()) {
                continue;
            }
            return maxOutPos;
        }
        if (this->sampleRate == -256 && (this->samplePosition & 0xFF) == 0) {
            if (AudioChannel::stereo) {
                return SoundPcmStream::mixBackwardStereo((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
            }
            return SoundPcmStream::mixBackwardMono((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this));
        }
        if (AudioChannel::stereo) {
            return SoundPcmStream::mixBackwardStereoResampled((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->leftVolume, this->rightVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
        }
        return SoundPcmStream::mixBackwardMonoResampled((jvm::jcast<PcmSound>(this->sound))->samples, output, this->samplePosition, outPos, this->currentVolume, maxOutPos, sampleEnd, jvm::Ref<SoundPcmStream>(this), this->sampleRate, boundarySample);
    }
}

// client!b.g ()I
jint SoundPcmStream::getAbsoluteRate() {
    JSYNCHRONIZED(monitor);
    return this->sampleRate < 0 ? -this->sampleRate : this->sampleRate;
}

// client!b.h ()V
void SoundPcmStream::cancelTransition() {
    if (this->fadeRemaining == 0) {
        return;
    }
    if (this->volume == JINT_MIN) {
        this->volume = 0;
    }
    this->fadeRemaining = 0;
    this->recalculateChannelVolumes();
}

// client!b.c (II)V
void SoundPcmStream::setVolumeAndPan(jint volume, jint pan) {
    JSYNCHRONIZED(monitor);
    this->volume = volume;
    this->pan = pan;
    this->fadeRemaining = 0;
    this->recalculateChannelVolumes();
}

// client!b.a (Z)V
void SoundPcmStream::reverseDirection() {
    JSYNCHRONIZED(monitor);
    this->sampleRate = (this->sampleRate ^ (this->sampleRate >> 31)) + (jvm::iushr(this->sampleRate, 31));
    this->sampleRate = -this->sampleRate;
}

// client!b.i (I)V
void SoundPcmStream::setRate(jint rate) {
    JSYNCHRONIZED(monitor);
    if (this->sampleRate < 0) {
        this->sampleRate = -rate;
    } else {
        this->sampleRate = rate;
    }
}

// client!b.i ()Z
jboolean SoundPcmStream::isOutOfBounds() {
    return (this->samplePosition < 0) || (this->samplePosition >= (jvm::jcast<PcmSound>(this->sound))->samples.length() << 8);
}

// client!b.j ()Z
jboolean SoundPcmStream::isTransitioning() {
    return this->fadeRemaining != 0;
}

// client!b.k ()V
void SoundPcmStream::recalculateChannelVolumes() {
    this->currentVolume = this->volume;
    this->leftVolume = SoundPcmStream::calculateLeftVolume(this->volume, this->pan);
    this->rightVolume = SoundPcmStream::calculateRightVolume(this->volume, this->pan);
}

// client!b.a (III)V
void SoundPcmStream::fadeToVolumeAndPan(jint duration, jint targetVolume, jint targetPan) {
    JSYNCHRONIZED(monitor);
    if (duration == 0) {
        this->setVolumeAndPan(targetVolume, targetPan);
        return;
    }
    jint targetRight = SoundPcmStream::calculateLeftVolume(targetVolume, targetPan);
    jint targetLeft = SoundPcmStream::calculateRightVolume(targetVolume, targetPan);
    if (this->leftVolume == targetRight && this->rightVolume == targetLeft) {
        this->fadeRemaining = 0;
        return;
    }
    jint maxDelta = targetVolume - this->currentVolume;
    if (this->currentVolume - targetVolume > maxDelta) {
        maxDelta = this->currentVolume - targetVolume;
    }
    if (targetRight - this->leftVolume > maxDelta) {
        maxDelta = targetRight - this->leftVolume;
    }
    if (this->leftVolume - targetRight > maxDelta) {
        maxDelta = this->leftVolume - targetRight;
    }
    if (targetLeft - this->rightVolume > maxDelta) {
        maxDelta = targetLeft - this->rightVolume;
    }
    if (this->rightVolume - targetLeft > maxDelta) {
        maxDelta = this->rightVolume - targetLeft;
    }
    if (duration > maxDelta) {
        duration = maxDelta;
    }
    this->fadeRemaining = duration;
    this->volume = targetVolume;
    this->pan = targetPan;
    this->volumeDelta = jvm::idiv((targetVolume - this->currentVolume), duration);
    this->leftVolumeDelta = jvm::idiv((targetRight - this->leftVolume), duration);
    this->rightVolumeDelta = jvm::idiv((targetLeft - this->rightVolume), duration);
}

// client!b.l ()I
jint SoundPcmStream::getPan() {
    JSYNCHRONIZED(monitor);
    return this->pan < 0 ? -1 : this->pan;
}

// client!b.d ()Lclient!qb;
jvm::Ref<PcmStream> SoundPcmStream::nextSubStream() {
    return jvm::Ref<PcmStream>();
}


} // namespace rt4
