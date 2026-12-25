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
    jvm::JArray<jvm::Ref<SynthInstrument> > instruments;
    int start{};
    int end{};

    explicit SynthSound(jvm::Ref<Buffer> buf);
    virtual ~SynthSound();

    static jvm::Ref<SynthSound> create(jvm::Ref<Js5> js5, int archive, int file);
    jvm::JArray<int8_t> getSamples();
    jvm::Ref<PcmSound> toPcmSound();
    int getStart();
};

} // namespace rt4

#endif
