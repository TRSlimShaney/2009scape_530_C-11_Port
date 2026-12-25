#include "rt4/PcmSound.h"

#include "rt4/PcmResampler.h"
#include "rt4/Sound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

PcmSound::PcmSound(int rate, jvm::JArray<int8_t> samples, int start, int end) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
}

PcmSound::PcmSound(int rate, jvm::JArray<int8_t> samples, int start, int end, bool pingPongLoop) {
    this->rate = rate;
    this->samples = samples;
    this->start = start;
    this->end = end;
    this->pingPongLoop = pingPongLoop;
}

PcmSound::~PcmSound() {
}

jvm::Ref<PcmSound> PcmSound::resample(jvm::Ref<PcmResampler> resampler) {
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
    return jvm::Ref<PcmSound>(this);
}

} // namespace rt4
