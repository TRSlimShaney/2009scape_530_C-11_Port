// rt4/SoundBank.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SoundBank -------------------------------------------------------------

// client!le.<init> (Lclient!ve;Lclient!ve;)V
SoundBank::SoundBank(jvm::Ref<Js5> synthArchive, jvm::Ref<Js5> vorbisArchive) {
    this->vorbisCache = jvm::jnew<HashTable>(256);  // field initializer
    this->cache = jvm::jnew<HashTable>(256);  // field initializer
    this->synthArchive = synthArchive;
    this->vorbisArchive = vorbisArchive;
}

SoundBank::~SoundBank() {
}

// client!le.a ([IIII)Lclient!kj;
jvm::Ref<PcmSound> SoundBank::getSynthSound(jvm::JArray<jint> samplingRates, jint group, jint file) {
    jint key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    jint key2 = key1 | (group << 16);
    jlong key = (jlong)key2;
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        jvm::Ref<SynthSound> synthSound = SynthSound::create(this->synthArchive, group, file);
        if (synthSound == nullptr) {
            return nullptr;
        }
        sound = synthSound->toPcmSound();
        this->cache->put(sound, key);
        if (samplingRates != nullptr) {
            samplingRates[0] -= sound->samples.length();
        }
        return sound;
    } else {
        return nullptr;
    }
}

// client!le.a (II[I)Lclient!kj;
jvm::Ref<PcmSound> SoundBank::getSynthSound(jint id, jvm::JArray<jint> samplingRates) {
    if (this->synthArchive->capacity() == 1) {
        return this->getSynthSound(samplingRates, 0, id);
    } else if (this->synthArchive->getGroupCapacity(id) == 1) {
        return this->getSynthSound(samplingRates, id, 0);
    } else {
        throw jvm::RuntimeException();
    }
}

// client!le.a (I[IIB)Lclient!kj;
jvm::Ref<PcmSound> SoundBank::getVorbisSound(jint group, jvm::JArray<jint> samplingRates, jint file) {
    jint key1 = file ^ ((jvm::iushr(group, 12)) | ((group << 4) & 0xFFF3));
    jint key2 = key1 | (group << 16);
    jlong key = (jlong)key2 ^ INT64_C(4294967296);
    jvm::Ref<PcmSound> sound = jvm::jcast<PcmSound>(this->cache->get(key));
    if (sound != nullptr) {
        return sound;
    } else if ((samplingRates == nullptr) || (samplingRates[0] > 0)) {
        jvm::Ref<VorbisSound> vorbisSound = jvm::jcast<VorbisSound>(this->vorbisCache->get(key));
        if (vorbisSound == nullptr) {
            vorbisSound = VorbisSound::create(this->vorbisArchive, group, file);
            if (vorbisSound == nullptr) {
                return nullptr;
            }
            this->vorbisCache->put(vorbisSound, key);
        }
        sound = vorbisSound->toPcmSound(samplingRates);
        if (sound == nullptr) {
            return nullptr;
        } else {
            vorbisSound->unlink();
            this->cache->put(sound, key);
            return sound;
        }
    } else {
        return nullptr;
    }
}

// client!le.b (II[I)Lclient!kj;
jvm::Ref<PcmSound> SoundBank::getVorbisSound(jint id, jvm::JArray<jint> samplingRates) {
    if (this->vorbisArchive->capacity() == 1) {
        return this->getVorbisSound(0, samplingRates, id);
    } else if (this->vorbisArchive->getGroupCapacity(id) == 1) {
        return this->getVorbisSound(id, samplingRates, 0);
    } else {
        throw jvm::RuntimeException();
    }
}


} // namespace rt4
