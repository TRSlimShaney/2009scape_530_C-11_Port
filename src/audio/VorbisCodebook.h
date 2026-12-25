#ifndef RT4_VORBISCODEBOOK_H
#define RT4_VORBISCODEBOOK_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisCodebook : public Object {
public:
    Array<int> entryTree;
    int dimensions{};
    int entries{};
    Array<int> lengths;
    Array<int> multiplicands;
    Array<Array<float>> valueVector;

    VorbisCodebook();

    static int lookup1Values(int entries, int dimensions);
    Array<float> decodeVq();
    void createEntryTree();
    int decodeScalar();
};

} // namespace rt4

#endif
