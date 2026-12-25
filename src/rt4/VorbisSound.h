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
    static jvm::JArray<float> trigB1;
    static jvm::JArray<float> trigC1;
    static jvm::JArray<int> bitReverse0;
    static jvm::JArray<jvm::Ref<VorbisResidue> > residues;
    static jvm::JArray<bool> modeBlockFlags;
    static int blockSize1;
    static jvm::JArray<jvm::Ref<VorbisMapping> > mappings;
    static jvm::JArray<float> trigA1;
    static jvm::JArray<float> trigA0;
    static int blockSize0;
    static jvm::JArray<float> vector;
    static jvm::JArray<jvm::Ref<VorbisCodebook> > codebooks;
    static jvm::JArray<jvm::Ref<VorbisFloor> > floors;
    static jvm::JArray<int> bitReverse1;
    static jvm::JArray<float> trigB0;
    static jvm::JArray<float> trigC0;
    static jvm::JArray<int> modeMappings;
    static int position;
    static int bitPosition;
    static jvm::JArray<int8_t> bytes;
    static bool codebooksLoaded;
    int prevN{};
    int samplesLen{};
    jvm::JArray<float> prevVector;
    bool pingPongLoop{};
    int start{};
    int end{};
    int rate{};
    jvm::JArray<jvm::JArray<int8_t> > packets;
    bool prevNoResidue{};
    int prevQuarter{};
    jvm::JArray<int8_t> samples;
    int packetIndex{};
    int sampleIndex{};

    explicit VorbisSound(jvm::JArray<int8_t> bytes);
    virtual ~VorbisSound();

    static float float32Unpack(int x);
    static bool ensureCodebooksLoaded(jvm::Ref<Js5> js5);
    static jvm::Ref<VorbisSound> create(jvm::Ref<Js5> js5, int archive, int file);
    static int readBit();
    static void setBytes(jvm::JArray<int8_t> data);
    static void decodeCodebooks(jvm::JArray<int8_t> data);
    static int readBits(int len);
    jvm::Ref<PcmSound> toPcmSound(jvm::JArray<int> budget);
    void decode(jvm::JArray<int8_t> data);
    jvm::JArray<float> decodePacket(int index);
};

} // namespace rt4

#endif
