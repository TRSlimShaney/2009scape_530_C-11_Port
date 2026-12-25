#ifndef RT4_VORBISMAPPING_H
#define RT4_VORBISMAPPING_H

#include "jvm/jvm.h"

namespace rt4 {

class VorbisMapping : public Object {
public:
    int submaps{};
    int mux{};
    Array<int> submapFloor;
    Array<int> submapResidue;

    VorbisMapping();
};

} // namespace rt4

#endif
