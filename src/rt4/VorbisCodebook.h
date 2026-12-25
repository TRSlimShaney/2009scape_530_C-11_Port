#ifndef RT4_VORBISCODEBOOK_H
#define RT4_VORBISCODEBOOK_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisCodebook : public jvm::JObject {
public:
    JArray<int> entryTree;
    int dimensions{};
    int entries{};
    JArray<int> lengths;
    JArray<int> multiplicands;
    JArray<JArray<float>> valueVector;

    VorbisCodebook();
    virtual ~VorbisCodebook();

    static int lookup1Values(int entries, int dimensions);
    JArray<float> decodeVq();
    void createEntryTree();
    int decodeScalar();
};

} // namespace rt4

#endif
