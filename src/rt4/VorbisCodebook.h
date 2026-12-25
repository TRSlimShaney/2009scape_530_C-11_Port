#ifndef RT4_VORBISCODEBOOK_H
#define RT4_VORBISCODEBOOK_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisCodebook : public jvm::JObject {
public:
    jvm::JArray<int> entryTree;
    int dimensions{};
    int entries{};
    jvm::JArray<int> lengths;
    jvm::JArray<int> multiplicands;
    jvm::JArray<jvm::JArray<float> > valueVector;

    VorbisCodebook();
    virtual ~VorbisCodebook();

    static int lookup1Values(int entries, int dimensions);
    jvm::JArray<float> decodeVq();
    void createEntryTree();
    int decodeScalar();
};

} // namespace rt4

#endif
