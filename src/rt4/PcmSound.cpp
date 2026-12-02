// rt4/PcmSound.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PcmSound.h"

#include "rt4/PcmResampler.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PcmSound --------------------------------------------------------------

// client!kj.<init> (I[BII)V
PcmSound::PcmSound(jint rate, jvm::JArray<jbyte> samples, jint start, jint end) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
}

// client!kj.<init> (I[BIIZ)V
PcmSound::PcmSound(jint rate, jvm::JArray<jbyte> samples, jint start, jint end, jboolean pingPongLoop) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
    this->pingPongLoop = pingPongLoop;
}

PcmSound::~PcmSound() {
}

// client!kj.a (Lclient!vj;)Lclient!kj;
jvm::Ref<PcmSound> PcmSound::resample(jvm::Ref<PcmResampler> resampler) {
    this->samples = resampler->resample(this->samples);
    this->rate = resampler->scaleRate(this->rate);
    if (this->start == this->end) {
        this->start = this->end = resampler->scalePosition(this->start);
    } else {
        this->start = resampler->scalePosition(this->start);
        this->end = resampler->scalePosition(this->end);
        if (this->start == this->end) {
            this->start--;
        }
    }
    return jvm::Ref<PcmSound>(this);
}


} // namespace rt4
