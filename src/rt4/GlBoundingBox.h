#ifndef RT4_GLBOUNDINGBOX_H
#define RT4_GLBOUNDINGBOX_H

#include "jvm/jvm.h"

namespace rt4 {

class GlBoundingBox : public jvm::JObject {
public:
    int16_t minY{};
    int16_t maxY{};
    int16_t cylinderRadius{};
    int16_t maxX{};
    int16_t minX{};
    int16_t maxZ{};
    int16_t minZ{};
    bool valid = false;

    GlBoundingBox();
    virtual ~GlBoundingBox();

};

} // namespace rt4

#endif
