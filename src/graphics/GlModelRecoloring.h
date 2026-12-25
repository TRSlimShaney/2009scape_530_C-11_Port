#ifndef RT4_GLMODELRECOLORING_H
#define RT4_GLMODELRECOLORING_H

#include "jvm/jvm.h"

namespace rt4 {

class GlModelRecoloring : public Object {
public:
    Array<int16_t> retextureDst;
    Array<int16_t> recolorSrc;
    Array<int16_t> retextureSrc;
    Array<int16_t> recolorDst;
};

} // namespace rt4

#endif
