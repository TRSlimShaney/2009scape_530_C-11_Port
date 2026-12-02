// rt4/SynthSound.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SynthSound.h"

#include "rt4/Buffer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/Js5.h"
#include "rt4/PcmSound.h"
#include "rt4/SynthInstrument.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SynthSound ------------------------------------------------------------

// client!sl.<init> (Lclient!wa;)V
SynthSound::SynthSound(jvm::Ref<Buffer> buf) {
    this->instruments = jvm::JArray<jvm::Ref<SynthInstrument> >(10);  // field initializer
    for (jint i = 0; i < 10; i++) {
        jint type = buf->g1();
        if (type != 0) {
            buf->offset--;
            this->instruments[i] = jvm::jnew<SynthInstrument>();
            this->instruments[i]->decode(buf);
        }
    }
    this->start = buf->g2();
    this->end = buf->g2();
}

SynthSound::~SynthSound() {
}

// client!sl.a (Lclient!ve;II)Lclient!sl;
jvm::Ref<SynthSound> SynthSound::create(jvm::Ref<Js5> js5, jint archive, jint file) {
    jvm::JArray<jbyte> data = js5->fetchFile(archive, file);
    return data == nullptr ? jvm::Ref<SynthSound>() : jvm::jnew<SynthSound>(jvm::jnew<Buffer>(data));
}

// client!sl.a ()[B
jvm::JArray<jbyte> SynthSound::getSamples() {
    jint totalLen = 0;
    jint i = 0;
    for (i = 0; i < 10; i++) {
        if (this->instruments[i] != nullptr && this->instruments[i]->length + this->instruments[i]->start > totalLen) {
            totalLen = this->instruments[i]->length + this->instruments[i]->start;
        }
    }
    if (totalLen == 0) {
        return jvm::JArray<jbyte>(0);
    }
    i = totalLen * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
    jvm::JArray<jbyte> output = jvm::JArray<jbyte>(i);
    for (jint j = 0; j < 10; j++) {
        if (this->instruments[j] != nullptr) {
            jint sampleLen = this->instruments[j]->length * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            jint sampleStart = this->instruments[j]->start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            jvm::JArray<jint> samples = this->instruments[j]->getSamples(sampleLen, this->instruments[j]->length);
            for (jint k = 0; k < sampleLen; k++) {
                jint mixed = output[k + sampleStart] + (samples[k] >> 8);
                if (((mixed + 128) & -256) != 0) {
                    mixed = (mixed >> 31) ^ 0x7F;
                }
                output[k + sampleStart] = (jbyte)mixed;
            }
        }
    }
    return output;
}

// client!sl.b ()Lclient!kj;
jvm::Ref<PcmSound> SynthSound::toPcmSound() {
    jvm::JArray<jbyte> samples = this->getSamples();
    return jvm::jnew<PcmSound>(GlobalConfig::AUDIO_SAMPLE_RATE, samples, this->start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000, this->end * GlobalConfig::AUDIO_SAMPLE_RATE / 1000);
}

// client!sl.c ()I
jint SynthSound::getStart() {
    jint minTick = 9999999;
    jint i = 0;
    for (i = 0; i < 10; i++) {
        if (this->instruments[i] != nullptr && this->instruments[i]->start / 20 < minTick) {
            minTick = this->instruments[i]->start / 20;
        }
    }
    if (this->start < this->end && this->start / 20 < minTick) {
        minTick = this->start / 20;
    }
    if ((minTick == 9999999) || (minTick == 0)) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (this->instruments[i] != nullptr) {
            this->instruments[i]->start -= minTick * 20;
        }
    }
    if (this->start < this->end) {
        this->start -= minTick * 20;
        this->end -= minTick * 20;
    }
    return minTick;
}


} // namespace rt4
