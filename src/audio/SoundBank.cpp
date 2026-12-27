#include "audio/SoundBank.h"

#include "core/Errors.h"
#include "audio/SynthSound.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"
#include "cache/Js5.h"
#include "core/Object.h"

namespace rt4 {

namespace {

// An archive has its sounds either all in one group, or each in a group of its own.
struct Place {
    int group, file;

    Place(Js5& archive, int id) : group(id), file(0) {
        if (archive.capacity() == 1) {
            group = 0;
            file = id;
        } else if (archive.getGroupCapacity(id) != 1) {
            throw Error();
        }
    }
};

} // namespace

SoundBank::SoundBank(Js5& synthArchive, Js5& vorbisArchive, Owned<VorbisSetup>& vorbisSetup)
    : synthArchive_(synthArchive), vorbisArchive_(vorbisArchive), vorbisSetup_(vorbisSetup) {}

SoundBank::~SoundBank() = default;

Ref<PcmSound> SoundBank::getSynthSound(int id, int& budget) {
    const auto known = synthSounds_.find(id);
    if (known != synthSounds_.end()) return known->second;
    if (budget <= 0) return nullptr;
    const Place place(synthArchive_, id);
    const Owned<SynthSound> synth = SynthSound::create(synthArchive_, place.group, place.file);
    if (synth == nullptr) return nullptr;
    const Ref<PcmSound> sound = synth->toPcmSound();
    budget -= sound->samples.length();
    return synthSounds_[id] = sound;
}

Ref<PcmSound> SoundBank::getVorbisSound(int id, int& budget) {
    const auto known = vorbisSounds_.find(id);
    if (known != vorbisSounds_.end()) return known->second;
    if (budget <= 0) return nullptr;
    Owned<VorbisSound>& vorbis = decoding_[id];
    if (vorbis == nullptr) {
        const Place place(vorbisArchive_, id);
        vorbis = VorbisSound::create(vorbisArchive_, vorbisSetup_, place.group, place.file);
        if (vorbis == nullptr) return nullptr;
    }
    const Ref<PcmSound> sound = vorbis->toPcmSound(&budget);
    if (sound == nullptr) return nullptr;
    decoding_.erase(id);
    return vorbisSounds_[id] = sound;
}

} // namespace rt4
