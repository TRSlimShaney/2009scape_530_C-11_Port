#include "rt4/SynthEnvelope.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SynthEnvelope::SynthEnvelope() {
    times = jvm::JArray<int>(2);
    levels = jvm::JArray<int>(2);
    times[0] = 0;
    times[1] = 65535;
    levels[0] = 0;
    levels[1] = 65535;
}

SynthEnvelope::~SynthEnvelope() {
}

int SynthEnvelope::nextLevel(int duration) {
    if (time_ >= nextTime) {
        level = levels[phase++] << 15;
        if (phase >= stages) {
            phase = stages - 1;
        }
        nextTime = jvm::d2i(((double)times[phase] / 65536.0 * (double)duration));
        if (nextTime > time_) {
            slope = jvm::idiv(((levels[phase] << 15) - level), (nextTime - time_));
        }
    }
    level += slope;
    time_++;
    return (level - slope) >> 15;
}

void SynthEnvelope::reset() {
    nextTime = 0;
    phase = 0;
    slope = 0;
    level = 0;
    time_ = 0;
}

void SynthEnvelope::decodeStages(jvm::Ref<Buffer> buf) {
    stages = buf->g1();
    times = jvm::JArray<int>(stages);
    levels = jvm::JArray<int>(stages);
    for (int i = 0; i < stages; i++) {
        times[i] = buf->g2();
        levels[i] = buf->g2();
    }
}

void SynthEnvelope::decode(jvm::Ref<Buffer> buf) {
    wavetable = buf->g1();
    minInterval = buf->g4();
    maxInterval = buf->g4();
    decodeStages(buf);
}

} // namespace rt4
