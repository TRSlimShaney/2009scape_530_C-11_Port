#include "audio/MixerPcmStream.h"

#include <algorithm>
#include <vector>

#include "core/UniqueArray.h"

namespace rt4 {

void MixerPcmStream::addSubStream(const Ref<PcmStream>& stream) {
    AudioLock lock;
    streams_.insert(streams_.begin(), stream);
}

void MixerPcmStream::removeSubStream(const Ref<PcmStream>& stream) {
    AudioLock lock;
    streams_.erase(std::remove(streams_.begin(), streams_.end(), stream), streams_.end());
}

void MixerPcmStream::listParts(std::vector<PcmStream*>& parts) {
    for (const Ref<PcmStream>& stream : streams_) {
        if (!stream->finished) parts.push_back(stream.get());
    }
}

void MixerPcmStream::read(ArrayView<int> buffer, int offset, int frames) {
    for (const Ref<PcmStream>& stream : streams_) stream->readIfActive(buffer, offset, frames);
    dropFinished();
}

void MixerPcmStream::skip(int frames) {
    for (const Ref<PcmStream>& stream : streams_) stream->skip(frames);
    dropFinished();
}

void MixerPcmStream::dropFinished() {
    streams_.erase(std::remove_if(streams_.begin(), streams_.end(), [](const Ref<PcmStream>& stream) { return stream->finished; }), streams_.end());
}

} // namespace rt4
