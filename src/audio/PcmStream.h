#ifndef RT4_PCMSTREAM_H
#define RT4_PCMSTREAM_H

#include <mutex>
#include <vector>

#include "audio/PcmSound.h"
#include "core/UniqueArray.h"

namespace rt4 {

// Held by the audio thread while it mixes, and by the game while it changes something that is
// being played. It is one lock for all streams, as they are parts of each other.
class AudioLock {
public:
    AudioLock() : lock_(mutex()) {}

private:
    static std::recursive_mutex& mutex() {
        static std::recursive_mutex instance;
        return instance;
    }
    std::lock_guard<std::recursive_mutex> lock_;
};

// Something that can be heard. A frame is one moment of the output: one number in mono, two (left
// and right) in stereo.
class PcmStream : public Object {
public:
    Ref<PcmSound> sound;    // what it plays, if that is a single sound
    int priority = 0;       // 0 to 255
    bool active = true;     // whether it is heard, or only goes on in silence
    bool isOnChip = false;  // not in the original: a SoundChip plays it, which has voices of its own, and has to hear of each change
    bool finished = false;  // it has nothing more to play

    // How many of the voices that can be heard at once it takes itself, without its parts.
    virtual int getActiveChannelCount() { return 0; }
    virtual int getEffectiveVolume() { return 255; }  // 0 to 255
    // Adds the streams this one is made of to the list.
    virtual void listParts(std::vector<PcmStream*>& parts) {}

    // Adds the next frames to those already in the buffer. The offset counts frames too.
    virtual void read(ArrayView<int> buffer, int offset, int frames) = 0;
    // Goes on as if the next frames had been read.
    virtual void skip(int frames) = 0;

    void readIfActive(ArrayView<int> buffer, int offset, int frames) {
        if (active || isOnChip) read(buffer, offset, frames);
        else skip(frames);
    }
};

} // namespace rt4

#endif
