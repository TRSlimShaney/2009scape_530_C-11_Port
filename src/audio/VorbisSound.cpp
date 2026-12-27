#include "audio/VorbisSound.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "audio/VorbisSetup.h"
#include "cache/Js5.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/Buffer.h"
#include "core/Errors.h"
#include "core/IntUtils.h"

namespace rt4 {

namespace {

const int LONGEST = 1 << 22;  // samples: 256 steps for each, and twice that, are an int

// Shared by all sounds. The packets give the modes, and these how they were packed.
const VorbisSetup* setup;

// The slope of a window that goes up over the given number of samples
float windowAt(int sample, int length, double from) {
    const float sine = (float)std::sin(((double)sample + 0.5) / (double)length * 0.5 * 3.141592653589793 + from);
    return (float)std::sin((double)sine * 1.5707963267948966 * (double)sine);
}

} // namespace

VorbisSound::VorbisSound(const Array<int8_t>& data) {
    Buffer buffer(data);
    rate_ = buffer.g4();
    const int length = buffer.g4();
    if (rate_ <= 0 || rate_ > 1 << 20 || length < 0 || length >= LONGEST) throw Error("Bad sound");
    samples_ = Array<int8_t>(length);
    start_ = buffer.g4();
    end_ = buffer.g4();
    pingPongLoop_ = end_ < 0;
    if (pingPongLoop_) end_ = ~end_;
    const int packets = buffer.g4();
    if (packets < 0 || packets > data.length() - buffer.offset) throw Error("Bad number of packets");
    packets_.resize(packets);
    for (Array<int8_t>& packet : packets_) {
        int length = 0, part;
        do {
            part = buffer.g1();
            length += part;
        } while (part == 255);
        if (length > data.length() - buffer.offset) throw Error("Bad length of a packet");
        packet = Array<int8_t>(length);
        buffer.gdata(length, packet);
    }
}

Owned<VorbisSound> VorbisSound::create(Js5& archive, int group, int file) {
    if (setup == nullptr) {
        const Array<int8_t> header = archive.fetchFile(0, 0);
        if (header == nullptr) {
            archive.isFileReady(group, file);
            return nullptr;
        }
        setup = new VorbisSetup(header);
    }
    const Array<int8_t> data = archive.fetchFile(group, file);
    return data == nullptr ? nullptr : makeOwned<VorbisSound>(data);
}

Ref<PcmSound> VorbisSound::toPcmSound(int* budget) {
    for (; packetsDone_ < packets_.size(); packetsDone_++) {
        if (budget != nullptr && *budget <= 0) return nullptr;
        const std::vector<float> decoded = decodePacket(packets_[packetsDone_]);
        const int count = std::min((int)decoded.size(), samples_.length() - samplesDone_);
        for (int i = 0; i < count; i++) {
            const int sample = truncToInt(decoded[i] * 128.0f + 128.0f);
            samples_.at(samplesDone_++) = (int8_t)(std::max(0, std::min(sample, 255)) - 128);
        }
        if (budget != nullptr) *budget -= count;
    }
    return makeRef<PcmSound>(rate_, samples_, start_, end_, pingPongLoop_);
}

// Returns the samples from the middle of the last block to the middle of this one.
std::vector<float> VorbisSound::decodePacket(const Array<int8_t>& packet) {
    VorbisBits bits(packet);
    bits.readBit();
    const size_t number = (size_t)bits.read(ints::bitLength((int)setup->modes.size() - 1));
    if (number >= setup->modes.size()) throw Error("Bad mode of a packet");
    const VorbisSetup::Mode& mode = setup->modes[number];
    const int size = setup->transforms[mode.isLong].size();
    const int shortSize = setup->transforms[0].size();
    const bool isPreviousLong = mode.isLong && bits.readBit();
    const bool isNextLong = mode.isLong && bits.readBit();

    // Next to a short block, a long one has short slopes.
    const int leftLength = mode.isLong && !isPreviousLong ? shortSize / 2 : size / 2;
    const int rightLength = mode.isLong && !isNextLong ? shortSize / 2 : size / 2;
    const int leftStart = size / 4 - leftLength / 2;
    const int rightStart = size - size / 4 - rightLength / 2, rightEnd = rightStart + rightLength;

    const VorbisMapping& mapping = setup->mappings[mode.mapping];
    const VorbisFloor& floor = setup->floors[mapping.floors[mapping.channel]];
    VorbisFloor::Curve curve;
    Block block;
    block.size = size;
    block.windowEnd = rightEnd;
    if (floor.decode(bits, setup->codebooks, curve)) {
        block.samples.resize(size);
        for (int residue : mapping.residues) setup->residues[residue].decode(bits, setup->codebooks, block.samples, size / 2);
        floor.apply(curve, block.samples, size / 2);
        setup->transforms[mode.isLong].run(block.samples);
        for (int i = 0; i < leftLength; i++) block.samples[leftStart + i] *= windowAt(i, leftLength, 0.0);
        for (int i = 0; i < rightLength; i++) block.samples[rightStart + i] *= windowAt(i, rightLength, 1.5707963267948966);
    }

    std::vector<float> output;
    if (last_.size > 0) {
        output.resize((last_.size + size) / 4);
        // What a packet says about the ones beside it has to be so.
        if (last_.windowEnd - last_.size / 2 > (int)output.size() || (int)output.size() - size / 2 + leftStart < 0) throw Error("Bad packet");
        if (!last_.samples.empty()) {
            for (int i = last_.size / 2; i < last_.windowEnd; i++) output[i - last_.size / 2] += last_.samples[i];
        }
        if (!block.samples.empty()) {
            const int offset = (int)output.size() - size / 2;
            for (int i = leftStart; i < size / 2; i++) output[offset + i] += block.samples[i];
        }
    }
    std::swap(last_, block);
    return output;
}

} // namespace rt4
