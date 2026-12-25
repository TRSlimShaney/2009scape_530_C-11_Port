#ifndef RT4_SOUNDBANK_H
#define RT4_SOUNDBANK_H

#include "jvm/jvm.h"

namespace rt4 {

class HashTable;
class Js5;
class PcmSound;

class SoundBank : public jvm::JObject {
public:
    jvm::Ref<HashTable> vorbisCache;
    jvm::Ref<HashTable> cache;
    jvm::Ref<Js5> synthArchive;
    jvm::Ref<Js5> vorbisArchive;

    SoundBank(jvm::Ref<Js5> synthArchive, jvm::Ref<Js5> vorbisArchive);
    virtual ~SoundBank();

    jvm::Ref<PcmSound> getSynthSound(jvm::JArray<int> samplingRates, int group, int file);
    jvm::Ref<PcmSound> getSynthSound(int id, jvm::JArray<int> samplingRates);
    jvm::Ref<PcmSound> getVorbisSound(int group, jvm::JArray<int> samplingRates, int file);
    jvm::Ref<PcmSound> getVorbisSound(int id, jvm::JArray<int> samplingRates);
};

} // namespace rt4

#endif
