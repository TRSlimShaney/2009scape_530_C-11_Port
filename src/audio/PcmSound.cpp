#include "audio/PcmSound.h"

#include <cmath>
#include <vector>

#include "cache/MediaFiles.h"

namespace rt4 {

namespace {

struct Head {
    int32_t rate, start, end, pingPongLoop, extra, length;  // the length is -1 if they are packed
};

} // namespace

bool PcmSound::packsSamples = true;

// A little longer, so that the loop has whole blocks: at most one of 28 samples, and the rate goes up with it. What is before the loop
// begins with a little silence, for the same reason. A loop that goes back and forth becomes one of both ways.
Ref<PcmSound> PcmSound::forChip(bool atHalfRate) const {
    const int BLOCK = PackedSamples::PER_BLOCK, count = samples.length();
    const bool isLoop = start >= 0 && start < end && end <= count;
    const int loopLength = isLoop ? (pingPongLoop ? 2 : 1) * (end - start) : 0;
    double stretch = atHalfRate ? 0.5 : 1.0;
    int newLoop = 0, newStart = 0;
    if (isLoop) {
        newLoop = std::max(1, (int)std::ceil(loopLength * stretch / BLOCK - 0.0001)) * BLOCK;
        stretch = (double)newLoop / loopLength;
        newStart = (int)std::ceil(start * stretch / BLOCK - 0.0001) * BLOCK;
    }
    const int newEnd = newStart + newLoop;
    const auto sampleAt = [&](int at, bool wraps) -> double {
        if (at < 0) return 0;
        if (wraps && at >= end) {
            at = (at - start) % loopLength;
            if (at >= end - start) at = loopLength - 1 - at;
            at += start;
        }
        return at < count ? samples[at] * 256.0 : 0;
    };
    // Between samples, by a window of a sine over x. If there will be fewer samples, without what those couldn't have.
    const double WIDTH = 12, PI = 3.14159265358979323846, cutOff = std::min(1.0, stretch);
    const int newCount = newEnd + (int)std::ceil((count - (isLoop ? end : 0)) * stretch);  // what is behind the loop is for notes without it
    std::vector<int16_t> made((size_t)newCount);
    for (int i = 0; i < newCount; i++) {
        const bool isBehind = i >= newEnd;
        const double place = isBehind ? (i - newEnd) / stretch + (isLoop ? end : 0) : (i - newStart) / stretch + start;
        const int from = (int)std::ceil(place - WIDTH / cutOff), to = (int)std::floor(place + WIDTH / cutOff);
        double sum = 0, weights = 0;
        for (int at = from; at <= to; at++) {
            const double away = (at - place) * cutOff, angle = away * PI;
            const double weight = (std::fabs(away) < 1e-9 ? 1.0 : std::sin(angle) / angle) * (0.5 + 0.5 * std::cos(angle / WIDTH));
            sum += weight * sampleAt(at, isLoop && !isBehind);
            weights += weight;
        }
        made[(size_t)i] = (int16_t)std::max(-32768.0, std::min(std::floor(sum / weights + 0.5), 32767.0));
    }
    return makeRef<PcmSound>((int)std::floor(rate * stretch + 0.5), PackedSamples(made, newStart, newEnd), newStart, newEnd, false);
}

Ref<PcmSound> PcmSound::read(MediaFiles& media, int kind, int id, int source, int& extra) {
    const Array<int8_t> bytes = media.read(kind, id, source);
    if (bytes == nullptr) return nullptr;
    MediaBytes from(bytes);
    Head head;
    from.one(head);
    extra = head.extra;
    if (head.length == -1) {
        PackedSamples packed;
        packed.io(from);
        return makeRef<PcmSound>(head.rate, packed, head.start, head.end, head.pingPongLoop != 0);
    }
    Array<int8_t> samples;
    from.all(samples, head.length);
    return makeRef<PcmSound>(head.rate, samples, head.start, head.end, head.pingPongLoop != 0);
}

void PcmSound::keep(MediaFiles& media, int kind, int id, int source, int extra) const {
    MediaBytes out;
    Head head = {rate, start, end, pingPongLoop, extra, packed.isEmpty() ? samples.length() : -1};
    out.one(head);
    if (packed.isEmpty()) {
        Array<int8_t> all = samples;
        out.all(all, all.length());
    } else {
        PackedSamples all = packed;
        all.io(out);
    }
    media.write(kind, id, source, out.bytes.data(), (int)out.bytes.size());
}

} // namespace rt4
