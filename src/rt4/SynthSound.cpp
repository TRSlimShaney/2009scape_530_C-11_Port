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

SynthSound::SynthSound(jvm::Ref<Buffer> buf) {
    instruments = jvm::JArray<jvm::Ref<SynthInstrument> >(10);
    for (int i = 0; i < 10; i++) {
        int type = buf->g1();
        if (type != 0) {
            buf->offset--;
            instruments[i] = jvm::jnew<SynthInstrument>();
            instruments[i]->decode(buf);
        }
    }
    start = buf->g2();
    end = buf->g2();
}

SynthSound::~SynthSound() {
}

jvm::Ref<SynthSound> SynthSound::create(jvm::Ref<Js5> js5, int archive, int file) {
    jvm::JArray<int8_t> data = js5->fetchFile(archive, file);
    return data == nullptr ? jvm::Ref<SynthSound>() : jvm::jnew<SynthSound>(jvm::jnew<Buffer>(data));
}

jvm::JArray<int8_t> SynthSound::getSamples() {
    int totalLen = 0;
    int i = 0;
    for (i = 0; i < 10; i++) {
        if (instruments[i] != nullptr && instruments[i]->length + instruments[i]->start > totalLen) {
            totalLen = instruments[i]->length + instruments[i]->start;
        }
    }
    if (totalLen == 0) {
        return jvm::JArray<int8_t>(0);
    }
    i = totalLen * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
    jvm::JArray<int8_t> output = jvm::JArray<int8_t>(i);
    for (int j = 0; j < 10; j++) {
        if (instruments[j] != nullptr) {
            int sampleLen = instruments[j]->length * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            int sampleStart = instruments[j]->start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            jvm::JArray<int> samples = instruments[j]->getSamples(sampleLen, instruments[j]->length);
            for (int k = 0; k < sampleLen; k++) {
                int mixed = output[k + sampleStart] + (samples[k] >> 8);
                if (((mixed + 128) & -256) != 0) {
                    mixed = (mixed >> 31) ^ 0x7F;
                }
                output[k + sampleStart] = (int8_t)mixed;
            }
        }
    }
    return output;
}

jvm::Ref<PcmSound> SynthSound::toPcmSound() {
    jvm::JArray<int8_t> samples = getSamples();
    return jvm::jnew<PcmSound>(GlobalConfig::AUDIO_SAMPLE_RATE, samples, start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000, end * GlobalConfig::AUDIO_SAMPLE_RATE / 1000);
}

int SynthSound::getStart() {
    int minTick = 9999999;
    int i = 0;
    for (i = 0; i < 10; i++) {
        if (instruments[i] != nullptr && instruments[i]->start / 20 < minTick) {
            minTick = instruments[i]->start / 20;
        }
    }
    if (start < end && start / 20 < minTick) {
        minTick = start / 20;
    }
    if ((minTick == 9999999) || (minTick == 0)) {
        return 0;
    }
    for (i = 0; i < 10; i++) {
        if (instruments[i] != nullptr) {
            instruments[i]->start -= minTick * 20;
        }
    }
    if (start < end) {
        start -= minTick * 20;
        end -= minTick * 20;
    }
    return minTick;
}

} // namespace rt4
