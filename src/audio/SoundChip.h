// Not in the original: a chip that plays packed samples (PackedSamples) by itself, as a PlayStation 2 has one. With one, the notes of
// a song aren't mixed: each says what its voice has to do, and when.
#ifndef RT4_SOUNDCHIP_H
#define RT4_SOUNDCHIP_H

#include <cstdint>
#include <vector>

#include "core/Object.h"

namespace rt4 {

class PcmSound;
class SoundPcmStream;

class SoundChip {
public:
    enum { VOICES = 48, RATE = 48000, ORDINARY = 4096, FASTEST = 0x3FFF, LOUDEST = 0x3FFF };  // a pitch of ORDINARY plays RATE samples a second
    enum What : uint8_t { START, CHANGE, STOP, NOW };  // NOW: nothing comes any more for what is before this

    // As the chip's program takes it, so it has to stay 16 bytes
    struct Command {
        uint32_t when;      // in frames of the song
        uint8_t voice;
        uint8_t what;
        uint16_t pitch;
        uint16_t left, right;  // the volumes; with CHANGE they are reached after some frames
        uint32_t place;     // START: the block to begin with << 15 | how many blocks the loop's start is behind it, in 15 bits. CHANGE: the frames
    };

    static SoundChip* chip;  // null if there is none

    virtual ~SoundChip();
    virtual bool isReady() = 0;  // to take sounds: for a moment after forgetAll, the last notes can still be heard
    virtual int put(const uint8_t* blocks, int count) = 0;  // the first block of its memory that it took, or -1 if there is no room
    virtual void forgetAll() = 0;
    virtual void send(const Command* commands, int count) = 0;  // the first one is a NOW, and each other one is for then or later
};

// Which note has which voice. Only for the thread that mixes, or with AudioLock.
class ChipVoices {
public:
    static void end(int frames);  // of a block, which are all done: the chip gets what came up in them
    static uint32_t timeOf(int offset) { return start_ + (uint32_t)offset; }

    // For a stream that is to be heard; -1 if all voices are louder than it
    static int take(SoundPcmStream& stream, int loudness);
    static void tell(int voice, int loudness) { voices_[voice].loudness = loudness; }
    static void giveBack(int voice) { voices_[voice].stream = nullptr; }
    static void add(SoundChip::Command command);
    static uint16_t pitchOf(int sampleRate);

    // Puts a sound that was made for the chip into its memory, and returns what stands for it there; null if it has no room.
    static Ref<PcmSound> move(const PcmSound& sound, bool isLooped);

private:
    struct Voice {
        SoundPcmStream* stream;
        int loudness;
        uint32_t last;  // when its last command was
    };
    static Voice voices_[SoundChip::VOICES];
    static std::vector<SoundChip::Command> commands_;
    static uint32_t start_;
    static int next_;
};

} // namespace rt4

#endif
