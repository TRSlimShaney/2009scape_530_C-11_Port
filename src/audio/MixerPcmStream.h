#ifndef RT4_MIXERPCMSTREAM_H
#define RT4_MIXERPCMSTREAM_H

#include <vector>

#include "audio/PcmStream.h"
#include "core/UniqueArray.h"

namespace rt4 {

// Plays any number of streams at once, and lets go of those that have finished.
class MixerPcmStream : public PcmStream {
public:
    void addSubStream(const Ref<PcmStream>& stream);
    void removeSubStream(const Ref<PcmStream>& stream);

    void listParts(std::vector<PcmStream*>& parts) override;
    void read(ArrayView<int> buffer, int offset, int frames) override;
    void skip(int frames) override;

private:
    void dropFinished();

    std::vector<Ref<PcmStream>> streams_;  // the last one added goes first
};

} // namespace rt4

#endif
