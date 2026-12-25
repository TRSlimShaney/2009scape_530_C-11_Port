#include "audio/PcmSound.h"

#include "audio/PcmResampler.h"
#include "audio/Sound.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

PcmSound::PcmSound(int rate, JArray<int8_t> samples, int start, int end) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
}

PcmSound::PcmSound(int rate, JArray<int8_t> samples, int start, int end, bool pingPongLoop) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
    this->pingPongLoop = pingPongLoop;
}

Ref<PcmSound> PcmSound::resample(Ref<PcmResampler> resampler) {
    samples = resampler->resample(samples);
    rate = resampler->scaleRate(rate);
    if (start == end) {
        start = end = resampler->scalePosition(start);
    } else {
        start = resampler->scalePosition(start);
        end = resampler->scalePosition(end);
        if (start == end) {
            start--;
        }
    }
    return Ref<PcmSound>(this);
}

} // namespace rt4
