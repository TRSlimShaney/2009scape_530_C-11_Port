#include "audio/PcmSound.h"

#include "cache/MediaFiles.h"

namespace rt4 {

namespace {

struct Head {
    int32_t rate, start, end, pingPongLoop, extra, length;
};

} // namespace

Ref<PcmSound> PcmSound::read(MediaFiles& media, int kind, int id, int source, int& extra) {
    const Array<int8_t> bytes = media.read(kind, id, source);
    if (bytes == nullptr) return nullptr;
    MediaBytes from(bytes);
    Head head;
    from.one(head);
    Array<int8_t> samples;
    from.all(samples, head.length);
    extra = head.extra;
    return makeRef<PcmSound>(head.rate, samples, head.start, head.end, head.pingPongLoop != 0);
}

void PcmSound::keep(MediaFiles& media, int kind, int id, int source, int extra) const {
    MediaBytes out;
    Head head = {rate, start, end, pingPongLoop, extra, samples.length()};
    out.one(head);
    Array<int8_t> all = samples;
    out.all(all, all.length());
    media.write(kind, id, source, out.bytes.data(), (int)out.bytes.size());
}

} // namespace rt4
