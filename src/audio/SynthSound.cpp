#include "audio/SynthSound.h"

#include <algorithm>
#include <cstdint>

#include "audio/SynthInstrument.h"
#include "cache/Js5.h"
#include "config/GlobalConfig.h"
#include "core/Array.h"
#include "core/Buffer.h"

namespace rt4 {

namespace {

int samplesIn(int millis) { return millis * GlobalConfig::AUDIO_SAMPLE_RATE / 1000; }

} // namespace

SynthSound::SynthSound(Buffer& data) {
    for (int i = 0; i < 10; i++) {
        if (data.g1() == 0) continue;
        data.offset--;
        instruments_.emplace_back(new SynthInstrument(data));
    }
    loopStart_ = data.g2();
    loopEnd_ = data.g2();
}

SynthSound::~SynthSound() = default;

Ref<SynthSound> SynthSound::create(const Ref<Js5>& archive, int group, int file) {
    const Array<int8_t> bytes = archive->fetchFile(group, file);
    if (bytes == nullptr) return nullptr;
    Buffer data(bytes);
    return makeRef<SynthSound>(data);
}

Ref<PcmSound> SynthSound::toPcmSound() const {
    int length = 0;
    for (const auto& instrument : instruments_) length = std::max(length, instrument->start + instrument->length);
    Array<int8_t> samples(samplesIn(length));
    for (const auto& instrument : instruments_) {
        const std::vector<int> played = instrument->play(samplesIn(instrument->length));
        int8_t* const target = samples.data() + samplesIn(instrument->start);
        for (size_t i = 0; i < played.size(); i++) target[i] = (int8_t)std::max(-128, std::min(target[i] + (played[i] >> 8), 127));
    }
    return makeRef<PcmSound>(GlobalConfig::AUDIO_SAMPLE_RATE, samples, samplesIn(loopStart_), samplesIn(loopEnd_));
}

int SynthSound::takeDelay() {
    const int MILLIS_PER_TICK = 20, NONE = 9999999;
    int ticks = NONE;
    for (const auto& instrument : instruments_) ticks = std::min(ticks, instrument->start / MILLIS_PER_TICK);
    if (loopStart_ < loopEnd_) ticks = std::min(ticks, loopStart_ / MILLIS_PER_TICK);
    if (ticks == NONE) return 0;
    for (const auto& instrument : instruments_) instrument->start -= ticks * MILLIS_PER_TICK;
    if (loopStart_ < loopEnd_) {
        loopStart_ -= ticks * MILLIS_PER_TICK;
        loopEnd_ -= ticks * MILLIS_PER_TICK;
    }
    return ticks;
}

} // namespace rt4
