#ifndef RT4_VORBISSOUND_H
#define RT4_VORBISSOUND_H

#include <cstdint>
#include <vector>

#include "audio/PcmSound.h"
#include "core/Array.h"
#include "core/Owned.h"

namespace rt4 {

class Js5;
struct VorbisSetup;

// A sound compressed with Vorbis: mono, and without the headers, which all sounds share.
class VorbisSound {
public:
    VorbisSound(const VorbisSetup& setup, const Array<int8_t>& data);
    // Null while something is being downloaded. The setup is that of all sounds in the archive, which the first
    // one loads; it has to stay as long as they do.
    static Owned<VorbisSound> create(Js5& archive, Owned<VorbisSetup>& setup, int group, int file);

    // Decodes it, as far as the budget of samples lasts if there is one; the next call goes on from
    // there. Returns null as long as it isn't done.
    Ref<PcmSound> toPcmSound(int* budget = nullptr);

private:
    // The second half of a decoded block, which overlaps with the block that follows.
    struct Block {
        std::vector<float> samples;  // all of it; empty if it is silent
        int size = 0;
        int windowEnd = 0;
    };

    std::vector<float> decodePacket(const Array<int8_t>& packet);

    const VorbisSetup& setup_;  // how the modes that the packets have were packed
    int rate_, start_, end_;
    bool pingPongLoop_;
    std::vector<Array<int8_t>> packets_;
    size_t packetsDone_ = 0;
    Array<int8_t> samples_;
    int samplesDone_ = 0;
    Block last_;
};

} // namespace rt4

#endif
