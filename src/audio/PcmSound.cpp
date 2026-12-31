#include "audio/PcmSound.h"

#include "cache/MediaFiles.h"

namespace rt4 {

namespace {

struct Head {
    int32_t rate, start, end, pingPongLoop, extra, length;  // the length is -1 if they are packed
};

} // namespace

bool PcmSound::packsSamples = true;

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
