// Samples for a sound chip (PcmSound::forChip), and what a note tells the chip (SoundChip, ChipVoices).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "audio/PcmSound.h"
#include "audio/SoundChip.h"
#include "audio/SoundPcmStream.h"

using namespace rt4;

namespace {

int s_bad = 0;

void check(bool isRight, const char* what) {
    if (isRight) return;
    s_bad++;
    std::printf("wrong: %s\n", what);
}

const double TURN = 2 * 3.14159265358979323846;

struct Chip : SoundChip {
    std::vector<uint8_t> memory;
    std::vector<Command> commands;
    bool isReady() override { return true; }
    int put(const uint8_t* blocks, int count) override {
        memory.assign(blocks, blocks + count * 16);
        return 100;
    }
    void forgetAll() override {}
    void send(const Command* more, int count) override { commands.insert(commands.end(), more, more + count); }
};

// A wave of 100 samples goes round in samples 150 to 350, or back and forth from a top to a bottom.
Ref<PcmSound> wave(bool pingPong) {
    Array<int8_t> samples(400);
    for (int i = 0; i < 400; i++) samples[i] = (int8_t)std::lround(100 * std::cos(TURN * (i - 150) / 100));
    return makeRef<PcmSound>(22050, samples, 150, pingPong ? 301 : 350, pingPong);
}

void checkLoop(bool pingPong, bool atHalfRate) {
    const Ref<PcmSound> sound = wave(pingPong)->forChip(atHalfRate);
    check(sound->start % 28 == 0 && sound->end % 28 == 0 && sound->end > sound->start, "the loop has whole blocks");
    check(!sound->pingPongLoop, "it goes one way");
    const double stretch = sound->rate / 22050.0, loop = (sound->end - sound->start) / stretch;
    check(std::fabs(loop - (pingPong ? 302 : 200)) < 0.1, "and takes as long as before");
    check(stretch >= (atHalfRate ? 0.49 : 1.0) && stretch < (atHalfRate ? 0.75 : 1.2), "the rate");
    std::vector<int16_t> all((size_t)sound->length());
    PackedSamples::Place place;
    sound->packed.unpack(0, sound->length(), all.data(), place);
    double worst = 0;
    for (int i = sound->start; i < sound->end; i++) {
        double at = (i - sound->start) / stretch;
        if (pingPong && at > 150.5) at = 301 - at;
        worst = std::max(worst, std::fabs(all[(size_t)i] - 25600 * std::cos(TURN * at / 100)));
    }
    check(worst < 2500, "it sounds the same");
}

void checkNote() {
    Chip chip;
    SoundChip::chip = &chip;
    const Ref<PcmSound> sound = ChipVoices::move(*wave(false)->forChip(false), true);
    check(sound != nullptr && sound->chipPlace == 100, "it is where the chip said");
    const size_t first = (size_t)sound->start / 28 * 16, last = chip.memory.size() - 16;
    check(chip.memory[first + 1] == 6 && chip.memory[last + 1] == 3, "the marks of the loop");
    {
        const Ref<SoundPcmStream> note = SoundPcmStream::create(sound, 256, 8000, 8192);
        note->setLoops(-1);
        Array<int> buffer(512);
        note->read(buffer, 0, 256);
        ChipVoices::end(256);
        note->read(buffer, 0, 100);
        note->fadeToVolumeAndPan(100, 4000, 8192);
        note->read(buffer, 100, 156);
        ChipVoices::end(256);
        for (const int value : buffer) check(value == 0, "nothing is mixed");
        note->fadeOutAndRelease(50);
        note->read(buffer, 0, 256);
        check(note->finished, "it ends");
        ChipVoices::end(256);
    }
    int counts[4] = {};
    uint32_t when = 0;
    for (const SoundChip::Command& command : chip.commands) {
        counts[command.what]++;
        check(command.when >= when, "in order");
        when = command.what == SoundChip::NOW ? command.when : when;
        if (command.what == SoundChip::START) check(command.pitch == 1882 && command.left == 8000 && command.right == 8000 && command.place >> 15 == 100, "how it starts");
    }
    check(counts[SoundChip::START] == 1 && counts[SoundChip::STOP] == 1 && counts[SoundChip::CHANGE] == 2, "once each, and both changes");
    SoundChip::chip = nullptr;
}

} // namespace

int main() {
    for (const bool pingPong : {false, true}) for (const bool atHalfRate : {false, true}) checkLoop(pingPong, atHalfRate);
    checkNote();
    std::printf("test_chip: %d mistakes\n", s_bad);
    return s_bad == 0 ? 0 : 1;
}
