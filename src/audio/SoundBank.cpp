#include "audio/SoundBank.h"

#include "core/Errors.h"
#include "audio/SoundChip.h"
#include "audio/SynthSound.h"
#include "audio/VorbisSetup.h"
#include "audio/VorbisSound.h"
#include "cache/Js5.h"
#include "cache/MediaFiles.h"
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
    const Ref<PcmSound> sound = SynthSound::get(synthArchive_, place.group, place.file, nullptr);
    if (sound == nullptr) return nullptr;
    budget -= sound->length();
    return synthSounds_[id] = sound;
}

Ref<PcmSound> SoundBank::getVorbisSound(int id, int& budget, bool isLooped) {
    // Not in the original: if there is a chip that plays them, it gets those that were made for it, for each of the two ways.
    MediaFiles* const chipMedia = SoundChip::chip != nullptr && vorbisArchive_.capacity() != 1 ? vorbisArchive_.media() : nullptr;
    if (chipMedia != nullptr) {
        const auto there = chipSounds_.find(id * 2 + isLooped);
        if (there != chipSounds_.end()) return there->second;
        if (budget <= 0 || !SoundChip::chip->isReady()) return nullptr;
        int none = 0;
        const Ref<PcmSound> kept = PcmSound::read(*chipMedia, MediaFiles::CHIP_SAMPLE, id, vorbisArchive_.getGroupChecksum(id), none);
        const Ref<PcmSound> moved = kept == nullptr || kept->packed.isEmpty() ? Ref<PcmSound>() : ChipVoices::move(*kept, isLooped && kept->end > kept->start);
        if (moved != nullptr) {
            budget -= moved->length() / 16;
            return chipSounds_[id * 2 + isLooped] = moved;
        }
    }
    const auto known = vorbisSounds_.find(id);
    if (known != vorbisSounds_.end()) return known->second;
    if (budget <= 0) return nullptr;
    Owned<VorbisSound>& vorbis = decoding_[id];
    const Place place(vorbisArchive_, id);
    MediaFiles* const media = place.file == 0 && PcmSound::packsSamples ? vorbisArchive_.media() : nullptr;  // not in the original
    if (vorbis == nullptr) {
        int none = 0;
        const Ref<PcmSound> kept = media == nullptr ? Ref<PcmSound>() : PcmSound::read(*media, MediaFiles::SAMPLE, place.group, vorbisArchive_.getGroupChecksum(place.group), none);
        if (kept != nullptr) {
            decoding_.erase(id);
            budget -= kept->length() / 16;  // it is only read
            return vorbisSounds_[id] = kept;
        }
        vorbis = VorbisSound::create(vorbisArchive_, vorbisSetup_, place.group, place.file);
        if (vorbis == nullptr) return nullptr;
    }
    Ref<PcmSound> sound = vorbis->toPcmSound(&budget);
    if (sound == nullptr) return nullptr;
    if (media != nullptr) sound = sound->toPacked();
    if (media != nullptr) sound->keep(*media, MediaFiles::SAMPLE, place.group, vorbisArchive_.getGroupChecksum(place.group), 0);
    decoding_.erase(id);
    return vorbisSounds_[id] = sound;
}

} // namespace rt4
