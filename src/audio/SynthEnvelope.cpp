#include "audio/SynthEnvelope.h"

#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

void SynthEnvelope::decode(Buffer& data) {
    form = data.g1();
    low = data.g4();
    high = data.g4();
    decodePoints(data);
}

void SynthEnvelope::decodePoints(Buffer& data) {
    points_.resize(data.g1());
    for (Point& point : points_) {
        point.time = data.g2();
        point.level = data.g2();
    }
}

void SynthEnvelope::reset() {
    point_ = 0;
    sample_ = pointSample_ = 0;
    level_ = slope_ = 0;
}

int SynthEnvelope::next(int sampleCount) {
    if (sample_ >= pointSample_) {
        if (points_.empty()) throw Error("An envelope without points");
        level_ = points_[point_].level << 15;
        if (point_ + 1 < points_.size()) point_++;
        pointSample_ = truncToInt((double)points_[point_].time / 65536.0 * (double)sampleCount);
        if (pointSample_ > sample_) slope_ = (int)((points_[point_].level << 15) - level_) / (pointSample_ - sample_);
    }
    const Wrapping level = level_;
    level_ += slope_;
    sample_++;
    return level >> 15;
}

} // namespace rt4
