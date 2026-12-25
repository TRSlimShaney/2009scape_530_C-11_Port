#ifndef RT4_GLMODELRECOLORING_H
#define RT4_GLMODELRECOLORING_H

#include "jvm/jvm.h"

namespace rt4 {

class GlModelRecoloring : public jvm::JObject {
public:
    JArray<int16_t> retextureDst;
    JArray<int16_t> recolorSrc;
    JArray<int16_t> retextureSrc;
    JArray<int16_t> recolorDst;

    GlModelRecoloring();
    virtual ~GlModelRecoloring();

};

} // namespace rt4

#endif
