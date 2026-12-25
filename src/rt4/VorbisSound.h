#ifndef RT4_VORBISSOUND_H
#define RT4_VORBISSOUND_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Js5;
class PcmSound;
class VorbisCodebook;
class VorbisFloor;
class VorbisMapping;
class VorbisResidue;

class VorbisSound : public Node {
public:
    static JArray<float> trigB1;
    static JArray<float> trigC1;
    static JArray<int> bitReverse0;
    static JArray<Ref<VorbisResidue>> residues;
    static JArray<bool> modeBlockFlags;
    static int blockSize1;
    static JArray<Ref<VorbisMapping>> mappings;
    static JArray<float> trigA1;
    static JArray<float> trigA0;
    static int blockSize0;
    static JArray<float> vector;
    static JArray<Ref<VorbisCodebook>> codebooks;
    static JArray<Ref<VorbisFloor>> floors;
    static JArray<int> bitReverse1;
    static JArray<float> trigB0;
    static JArray<float> trigC0;
    static JArray<int> modeMappings;
    static int position;
    static int bitPosition;
    static JArray<int8_t> bytes;
    static bool codebooksLoaded;
    int prevN{};
    int samplesLen{};
    JArray<float> prevVector;
    bool pingPongLoop{};
    int start{};
    int end{};
    int rate{};
    JArray<JArray<int8_t>> packets;
    bool prevNoResidue{};
    int prevQuarter{};
    JArray<int8_t> samples;
    int packetIndex{};
    int sampleIndex{};

    explicit VorbisSound(JArray<int8_t> bytes);
    virtual ~VorbisSound();

    static float float32Unpack(int x);
    static bool ensureCodebooksLoaded(Ref<Js5> js5);
    static Ref<VorbisSound> create(Ref<Js5> js5, int archive, int file);
    static int readBit();
    static void setBytes(JArray<int8_t> data);
    static void decodeCodebooks(JArray<int8_t> data);
    static int readBits(int len);
    Ref<PcmSound> toPcmSound(JArray<int> budget);
    void decode(JArray<int8_t> data);
    JArray<float> decodePacket(int index);
};

} // namespace rt4

#endif
