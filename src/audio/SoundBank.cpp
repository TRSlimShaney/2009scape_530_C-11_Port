#include "audio/SoundBank.h"

#include "audio/PcmSound.h"
#include "audio/SynthSound.h"
#include "audio/VorbisSound.h"
#include "cache/Js5.h"
#include "core/HashTable.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

SoundBank::SoundBank(Ref<Js5> synthArchive, Ref<Js5> vorbisArchive) {
    vorbisCache = jnew<HashTable>(256);
    cache = jnew<HashTable>(256);
    this->synthArchive = synthArchive;
    this->vorbisArchive = vorbisArchive;
}

SoundBank::~SoundBank() = default;

Ref<PcmSound> SoundBank::getSynthSound(JArray<int> samplingRates, int group, int file) {
    int key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    int key2 = key1 | (group << 16);
    int64_t key = (int64_t)key2;
    Ref<PcmSound> sound = jcast<PcmSound>(cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        Ref<SynthSound> synthSound = SynthSound::create(synthArchive, group, file);
        if (synthSound == nullptr) {
            return nullptr;
        }
        sound = synthSound->toPcmSound();
        cache->put(sound, key);
        if (samplingRates != nullptr) {
            samplingRates[0] -= sound->samples.length();
        }
        return sound;
    } else {
        return nullptr;
    }
}

Ref<PcmSound> SoundBank::getSynthSound(int id, JArray<int> samplingRates) {
    if (synthArchive->capacity() == 1) {
        return getSynthSound(samplingRates, 0, id);
    } else if (synthArchive->getGroupCapacity(id) == 1) {
        return getSynthSound(samplingRates, id, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

Ref<PcmSound> SoundBank::getVorbisSound(int group, JArray<int> samplingRates, int file) {
    int key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    int key2 = key1 | (group << 16);
    int64_t key = (int64_t)key2 ^ INT64_C(4294967296);
    Ref<PcmSound> sound = jcast<PcmSound>(cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        Ref<VorbisSound> vorbisSound = jcast<VorbisSound>(vorbisCache->get(key));
        if (vorbisSound == nullptr) {
            vorbisSound = VorbisSound::create(vorbisArchive, group, file);
            if (vorbisSound == nullptr) {
                return nullptr;
            }
            vorbisCache->put(vorbisSound, key);
        }
        sound = vorbisSound->toPcmSound(samplingRates);
        if (sound == nullptr) {
            return nullptr;
        } else {
            vorbisSound->unlink();
            cache->put(sound, key);
            return sound;
        }
    } else {
        return nullptr;
    }
}

Ref<PcmSound> SoundBank::getVorbisSound(int id, JArray<int> samplingRates) {
    if (vorbisArchive->capacity() == 1) {
        return getVorbisSound(0, samplingRates, id);
    } else if (vorbisArchive->getGroupCapacity(id) == 1) {
        return getVorbisSound(id, samplingRates, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

} // namespace rt4
