#ifndef RT4_SOUNDBANK_H
#define RT4_SOUNDBANK_H

#include <cstdint>
#include <unordered_map>

#include "audio/PcmSound.h"
#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Js5;
struct VorbisSetup;
class VorbisSound;

// The sounds that the instruments of a song play. Each call may decode as many samples as the
// budget has left, so that loading a song doesn't hold up the game: a sound is null until it is done.
class SoundBank {
public:
    SoundBank(Js5& synthArchive, Js5& vorbisArchive, Owned<VorbisSetup>& vorbisSetup);  // which it loads, if it isn't there
    ~SoundBank();

    Ref<PcmSound> getSynthSound(int id, int& budget);
    Ref<PcmSound> getVorbisSound(int id, int& budget, bool isLooped = false);  // whether the note plays its loop: for a SoundChip

private:
    Js5 &synthArchive_, &vorbisArchive_;
    Owned<VorbisSetup>& vorbisSetup_;
    std::unordered_map<int, Ref<PcmSound>> synthSounds_, vorbisSounds_, chipSounds_;
    std::unordered_map<int, Owned<VorbisSound>> decoding_;
};

} // namespace rt4

#endif
