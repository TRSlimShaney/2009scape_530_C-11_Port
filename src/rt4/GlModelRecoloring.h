#ifndef RT4_GLMODELRECOLORING_H
#define RT4_GLMODELRECOLORING_H

#include "jvm/jvm.h"

namespace rt4 {

class GlModelRecoloring : public jvm::JObject {
public:
    jvm::JArray<int16_t> retextureDst;
    jvm::JArray<int16_t> recolorSrc;
    jvm::JArray<int16_t> retextureSrc;
    jvm::JArray<int16_t> recolorDst;

    GlModelRecoloring();
    virtual ~GlModelRecoloring();

};

} // namespace rt4

#endif
