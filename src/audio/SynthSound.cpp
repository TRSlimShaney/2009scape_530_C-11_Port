#include "audio/SynthSound.h"

#include "audio/PcmSound.h"
#include "audio/SynthInstrument.h"
#include "cache/Js5.h"
#include "config/GlobalConfig.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SynthSound::SynthSound(Ref<Buffer> buf) {
    instruments = Array<Ref<SynthInstrument>>(10);
    for (int i = 0; i < 10; i++) {
        int type = buf->g1();
        if (type != 0) {
            buf->offset--;
            instruments[i] = makeRef<SynthInstrument>();
            instruments[i]->decode(buf);
        }
    }
    start = buf->g2();
    end = buf->g2();
}

SynthSound::~SynthSound() = default;

Ref<SynthSound> SynthSound::create(Ref<Js5> js5, int archive, int file) {
    Array<int8_t> data = js5->fetchFile(archive, file);
    return data == nullptr ? Ref<SynthSound>() : makeRef<SynthSound>(makeRef<Buffer>(data));
}

Array<int8_t> SynthSound::getSamples() {
    int totalLen = 0;
    int i = 0;
    for (i = 0; i < 10; i++) {
        if (instruments[i] != nullptr && instruments[i]->length + instruments[i]->start > totalLen) {
            totalLen = instruments[i]->length + instruments[i]->start;
        }
    }
    if (totalLen == 0) {
        return Array<int8_t>(0);
    }
    i = totalLen * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
    Array<int8_t> output = Array<int8_t>(i);
    for (int j = 0; j < 10; j++) {
        if (instruments[j] != nullptr) {
            int sampleLen = instruments[j]->length * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            int sampleStart = instruments[j]->start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000;
            Array<int> samples = instruments[j]->getSamples(sampleLen, instruments[j]->length);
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

Ref<PcmSound> SynthSound::toPcmSound() {
    Array<int8_t> samples = getSamples();
    return makeRef<PcmSound>(GlobalConfig::AUDIO_SAMPLE_RATE, samples, start * GlobalConfig::AUDIO_SAMPLE_RATE / 1000, end * GlobalConfig::AUDIO_SAMPLE_RATE / 1000);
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
