#ifndef RT4_PCMSOUND_H
#define RT4_PCMSOUND_H

#include "jvm/jvm.h"
#include "rt4/Sound.h"

namespace rt4 {

class PcmResampler;

class PcmSound : public Sound {
public:
    bool pingPongLoop{};
    int rate{};
    JArray<int8_t> samples;
    int start{};
    int end{};

    PcmSound(int rate, JArray<int8_t> samples, int start, int end);
    PcmSound(int rate, JArray<int8_t> samples, int start, int end, bool pingPongLoop);
    virtual ~PcmSound();

    Ref<PcmSound> resample(Ref<PcmResampler> resampler);
};

} // namespace rt4

#endif
