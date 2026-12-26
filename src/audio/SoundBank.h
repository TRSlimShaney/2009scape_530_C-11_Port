#ifndef RT4_SOUNDBANK_H
#define RT4_SOUNDBANK_H

#include <cstdint>
#include <unordered_map>

#include "audio/PcmSound.h"
#include "core/Object.h"

namespace rt4 {

class Js5;
class VorbisSound;

// The sounds that the instruments of a song play. Each call may decode as many samples as the
// budget has left, so that loading a song doesn't hold up the game: a sound is null until it is done.
class SoundBank : public Object {
public:
    SoundBank(const Ref<Js5>& synthArchive, const Ref<Js5>& vorbisArchive);
    ~SoundBank();

    Ref<PcmSound> getSynthSound(int id, int& budget);
    Ref<PcmSound> getVorbisSound(int id, int& budget);

private:
    const Ref<Js5> synthArchive_, vorbisArchive_;
    std::unordered_map<int, Ref<PcmSound>> synthSounds_, vorbisSounds_;
    std::unordered_map<int, Ref<VorbisSound>> decoding_;
};

} // namespace rt4

#endif
