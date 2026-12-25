#ifndef RT4_VORBISRESIDUE_H
#define RT4_VORBISRESIDUE_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisResidue : public Object {
public:
    int type{};
    int begin{};
    int end{};
    int partitionSize{};  // initializer not ported
    int classifications{};  // initializer not ported
    int classBook{};
    Array<int> books;

    VorbisResidue();

    void synthesize(Array<float> output, int size, bool doNotDecode);
};

} // namespace rt4

#endif
