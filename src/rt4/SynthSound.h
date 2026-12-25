#ifndef RT4_SYNTHSOUND_H
#define RT4_SYNTHSOUND_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Js5;
class PcmSound;
class SynthInstrument;

class SynthSound : public jvm::JObject {
public:
    JArray<Ref<SynthInstrument>> instruments;
    int start{};
    int end{};

    explicit SynthSound(Ref<Buffer> buf);
    virtual ~SynthSound();

    static Ref<SynthSound> create(Ref<Js5> js5, int archive, int file);
    JArray<int8_t> getSamples();
    Ref<PcmSound> toPcmSound();
    int getStart();
};

} // namespace rt4

#endif
