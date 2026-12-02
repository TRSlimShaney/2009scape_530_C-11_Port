// rt4/SynthEnvelope.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SynthEnvelope.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SynthEnvelope ---------------------------------------------------------

// client!ff.<init> ()V
SynthEnvelope::SynthEnvelope() {
    this->times = jvm::JArray<jint>(2);  // field initializer
    this->levels = jvm::JArray<jint>(2);  // field initializer
    this->times[0] = 0;
    this->times[1] = 65535;
    this->levels[0] = 0;
    this->levels[1] = 65535;
}

SynthEnvelope::~SynthEnvelope() {
}

// client!ff.a (I)I
jint SynthEnvelope::nextLevel(jint duration) {
    if (this->time_ >= this->nextTime) {
        this->level = this->levels[this->phase++] << 15;
        if (this->phase >= this->stages) {
            this->phase = this->stages - 1;
        }
        this->nextTime = jvm::d2i(((jdouble)this->times[this->phase] / 65536.0 * (jdouble)duration));
        if (this->nextTime > this->time_) {
            this->slope = jvm::idiv(((this->levels[this->phase] << 15) - this->level), (this->nextTime - this->time_));
        }
    }
    this->level += this->slope;
    this->time_++;
    return (this->level - this->slope) >> 15;
}

// client!ff.a ()V
void SynthEnvelope::reset() {
    this->nextTime = 0;
    this->phase = 0;
    this->slope = 0;
    this->level = 0;
    this->time_ = 0;
}

// client!ff.a (Lclient!wa;)V
void SynthEnvelope::decodeStages(jvm::Ref<Buffer> buf) {
    this->stages = buf->g1();
    this->times = jvm::JArray<jint>(this->stages);
    this->levels = jvm::JArray<jint>(this->stages);
    for (jint i = 0; i < this->stages; i++) {
        this->times[i] = buf->g2();
        this->levels[i] = buf->g2();
    }
}

// client!ff.b (Lclient!wa;)V
void SynthEnvelope::decode(jvm::Ref<Buffer> buf) {
    this->wavetable = buf->g1();
    this->minInterval = buf->g4();
    this->maxInterval = buf->g4();
    this->decodeStages(buf);
}


} // namespace rt4
