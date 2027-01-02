#include "audio/SoundChip.h"

#include <algorithm>

#include "audio/PcmSound.h"
#include "audio/SoundPcmStream.h"
#include "config/GlobalConfig.h"

namespace rt4 {

SoundChip* SoundChip::chip = nullptr;
SoundChip::~SoundChip() = default;

ChipVoices::Voice ChipVoices::voices_[SoundChip::VOICES] = {};
std::vector<SoundChip::Command> ChipVoices::commands_;
uint32_t ChipVoices::start_ = 0;
int ChipVoices::next_ = 0;

void ChipVoices::end(int frames) {
    const uint32_t start = start_;
    start_ += (uint32_t)frames;
    commands_.insert(commands_.begin(), {start, 0, SoundChip::NOW, 0, 0, 0, 0});
    // Each note has gone through the whole block before the next one.
    std::stable_sort(commands_.begin(), commands_.end(), [](const SoundChip::Command& a, const SoundChip::Command& b) { return a.when < b.when; });
    const bool isHeard = commands_.size() > 1 || std::any_of(voices_, voices_ + SoundChip::VOICES, [](const Voice& voice) { return voice.stream != nullptr; });
    if (SoundChip::chip != nullptr && isHeard) SoundChip::chip->send(commands_.data(), (int)commands_.size());
    commands_.clear();
}

// A note goes through a whole block before the next one does, which may get the same voice: for that, nothing may come sooner than
// what the voice was told before.
void ChipVoices::add(SoundChip::Command command) {
    uint32_t& last = voices_[command.voice].last;
    if ((int32_t)(command.when - last) < 0) command.when = last;
    last = command.when;
    commands_.push_back(command);
}

// The one that has been free for the longest, or else the quietest, if that is much quieter
int ChipVoices::take(SoundPcmStream& stream, int loudness) {
    int chosen = -1;
    for (int i = 0; i < SoundChip::VOICES && chosen == -1; i++) {
        const int voice = (next_ + i) % SoundChip::VOICES;
        if (voices_[voice].stream == nullptr) chosen = voice;
    }
    if (chosen == -1) {
        for (int i = 0; i < SoundChip::VOICES; i++) if (chosen == -1 || voices_[i].loudness < voices_[chosen].loudness) chosen = i;
        if (voices_[chosen].loudness >= loudness / 2) return -1;
        voices_[chosen].stream->loseVoice();
    }
    next_ = (chosen + 1) % SoundChip::VOICES;
    voices_[chosen].stream = &stream;
    voices_[chosen].loudness = loudness;
    return chosen;
}

uint16_t ChipVoices::pitchOf(int sampleRate) {
    const int64_t pitch = ((int64_t)sampleRate * GlobalConfig::AUDIO_SAMPLE_RATE * SoundChip::ORDINARY / SoundPcmStream::WHOLE + SoundChip::RATE / 2) / SoundChip::RATE;
    return (uint16_t)std::min<int64_t>(pitch, SoundChip::FASTEST);
}

Ref<PcmSound> ChipVoices::move(const PcmSound& sound, bool isLooped) {
    enum { LAST = 1, REPEAT = 2, LOOP_START = 4, PER_BLOCK = PackedSamples::PER_BLOCK, BLOCK_BYTES = PackedSamples::BLOCK_BYTES };
    const ArrayView<const uint8_t> blocks = sound.packed.blocks();
    const int count = isLooped ? sound.end / PER_BLOCK : blocks.length() / BLOCK_BYTES, loopStart = isLooped ? sound.start / PER_BLOCK : count;
    // Without a loop, the chip goes round in an empty block at the end, so that it never plays on into the next sound.
    std::vector<uint8_t> bytes(blocks.begin(), blocks.begin() + count * BLOCK_BYTES);
    if (!isLooped) bytes.resize(bytes.size() + BLOCK_BYTES, 0);
    for (size_t at = 1; at < bytes.size(); at += BLOCK_BYTES) bytes[at] = isLooped ? +REPEAT : 0;
    bytes[(size_t)loopStart * BLOCK_BYTES + 1] |= LOOP_START;
    bytes[bytes.size() - BLOCK_BYTES + 1] |= isLooped ? LAST | REPEAT : +LAST;
    const int place = SoundChip::chip->put(bytes.data(), (int)bytes.size() / BLOCK_BYTES);
    return place == -1 ? Ref<PcmSound>() : makeRef<PcmSound>(sound, place);
}

} // namespace rt4
