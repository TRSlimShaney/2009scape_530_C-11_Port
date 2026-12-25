#ifndef RT4_VORBISRESIDUE_H
#define RT4_VORBISRESIDUE_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisResidue : public jvm::JObject {
public:
    int type{};
    int begin{};
    int end{};
    int partitionSize{};  // initializer not ported
    int classifications{};  // initializer not ported
    int classBook{};
    jvm::JArray<int> books;

    VorbisResidue();
    virtual ~VorbisResidue();

    void synthesize(jvm::JArray<float> output, int size, bool doNotDecode);
};

} // namespace rt4

#endif
