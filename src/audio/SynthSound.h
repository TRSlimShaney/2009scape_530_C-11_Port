#ifndef RT4_SYNTHSOUND_H
#define RT4_SYNTHSOUND_H

#include <memory>
#include <vector>

#include "audio/PcmSound.h"
#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Buffer;
class Js5;
class SynthInstrument;

// A sound effect, made up of up to ten instruments that each play one tone.
class SynthSound {
public:
    explicit SynthSound(Buffer& data);
    ~SynthSound();
    static Owned<SynthSound> create(Js5& archive, int group, int file);  // null while it is being downloaded

    Ref<PcmSound> toPcmSound() const;
    // The same without making it, if MediaFiles has it. ticks: null, or what takeDelay would give, which it then does.
    static Ref<PcmSound> get(Js5& archive, int group, int file, int* ticks);  // null while it is being downloaded
    int takeDelay();  // removes the silence from the start, and returns how many game ticks that were

private:
    std::vector<std::unique_ptr<SynthInstrument>> instruments_;
    int loopStart_, loopEnd_;  // milliseconds
};

} // namespace rt4

#endif
