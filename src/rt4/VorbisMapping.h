#ifndef RT4_VORBISMAPPING_H
#define RT4_VORBISMAPPING_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisMapping : public jvm::JObject {
public:
    int submaps{};
    int mux{};
    jvm::JArray<int> submapFloor;
    jvm::JArray<int> submapResidue;

    VorbisMapping();
    virtual ~VorbisMapping();

};

} // namespace rt4

#endif
