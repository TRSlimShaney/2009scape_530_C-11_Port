#include "rt4/SoundBank.h"

#include "rt4/HashTable.h"
#include "rt4/Js5.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/SynthSound.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SoundBank::SoundBank(jvm::Ref<Js5> synthArchive, jvm::Ref<Js5> vorbisArchive) {
    vorbisCache = jvm::jnew<HashTable>(256);
    cache = jvm::jnew<HashTable>(256);
    this->synthArchive = synthArchive;
    this->vorbisArchive = vorbisArchive;
}

SoundBank::~SoundBank() {
}

jvm::Ref<PcmSound> SoundBank::getSynthSound(jvm::JArray<int> samplingRates, int group, int file) {
    int key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    int key2 = key1 | (group << 16);
    int64_t key = (int64_t)key2;
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        jvm::Ref<SynthSound> synthSound = SynthSound::create(synthArchive, group, file);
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

jvm::Ref<PcmSound> SoundBank::getSynthSound(int id, jvm::JArray<int> samplingRates) {
    if (synthArchive->capacity() == 1) {
        return getSynthSound(samplingRates, 0, id);
    } else if (synthArchive->getGroupCapacity(id) == 1) {
        return getSynthSound(samplingRates, id, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

jvm::Ref<PcmSound> SoundBank::getVorbisSound(int group, jvm::JArray<int> samplingRates, int file) {
    int key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    int key2 = key1 | (group << 16);
    int64_t key = (int64_t)key2 ^ INT64_C(4294967296);
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        jvm::Ref<VorbisSound> vorbisSound = jvm::jcast<VorbisSound>(vorbisCache->get(key));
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

jvm::Ref<PcmSound> SoundBank::getVorbisSound(int id, jvm::JArray<int> samplingRates) {
    if (vorbisArchive->capacity() == 1) {
        return getVorbisSound(0, samplingRates, id);
    } else if (vorbisArchive->getGroupCapacity(id) == 1) {
        return getVorbisSound(id, samplingRates, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

} // namespace rt4
