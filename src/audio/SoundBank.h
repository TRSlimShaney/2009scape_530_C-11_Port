#ifndef RT4_SOUNDBANK_H
#define RT4_SOUNDBANK_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisSound;
template <typename T> class HashTable;
class Js5;
class PcmSound;

class SoundBank : public jvm::JObject {
public:
    Ref<HashTable<VorbisSound>> vorbisCache;
    Ref<HashTable<PcmSound>> cache;
    Ref<Js5> synthArchive;
    Ref<Js5> vorbisArchive;

    SoundBank(Ref<Js5> synthArchive, Ref<Js5> vorbisArchive);
    virtual ~SoundBank();

    Ref<PcmSound> getSynthSound(JArray<int> samplingRates, int group, int file);
    Ref<PcmSound> getSynthSound(int id, JArray<int> samplingRates);
    Ref<PcmSound> getVorbisSound(int group, JArray<int> samplingRates, int file);
    Ref<PcmSound> getVorbisSound(int id, JArray<int> samplingRates);
};

} // namespace rt4

#endif
