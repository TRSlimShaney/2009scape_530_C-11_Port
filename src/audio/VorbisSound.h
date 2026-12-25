#ifndef RT4_VORBISSOUND_H
#define RT4_VORBISSOUND_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class Js5;
class PcmSound;
class VorbisCodebook;
class VorbisFloor;
class VorbisMapping;
class VorbisResidue;

class VorbisSound : public Node {
public:
    static Array<float> trigB1;
    static Array<float> trigC1;
    static Array<int> bitReverse0;
    static Array<Ref<VorbisResidue>> residues;
    static Array<bool> modeBlockFlags;
    static int blockSize1;
    static Array<Ref<VorbisMapping>> mappings;
    static Array<float> trigA1;
    static Array<float> trigA0;
    static int blockSize0;
    static Array<float> vector;
    static Array<Ref<VorbisCodebook>> codebooks;
    static Array<Ref<VorbisFloor>> floors;
    static Array<int> bitReverse1;
    static Array<float> trigB0;
    static Array<float> trigC0;
    static Array<int> modeMappings;
    static int position;
    static int bitPosition;
    static Array<int8_t> bytes;
    static bool codebooksLoaded;
    int prevN{};
    int samplesLen{};
    Array<float> prevVector;
    bool pingPongLoop{};
    int start{};
    int end{};
    int rate{};
    Array<Array<int8_t>> packets;
    bool prevNoResidue{};
    int prevQuarter{};
    Array<int8_t> samples;
    int packetIndex{};
    int sampleIndex{};

    explicit VorbisSound(Array<int8_t> bytes);

    static float float32Unpack(int x);
    static bool ensureCodebooksLoaded(Ref<Js5> js5);
    static Ref<VorbisSound> create(Ref<Js5> js5, int archive, int file);
    static int readBit();
    static void setBytes(Array<int8_t> data);
    static void decodeCodebooks(Array<int8_t> data);
    static int readBits(int len);
    Ref<PcmSound> toPcmSound(Array<int> budget);
    void decode(Array<int8_t> data);
    Array<float> decodePacket(int index);
};

} // namespace rt4

#endif
