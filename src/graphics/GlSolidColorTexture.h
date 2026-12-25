#ifndef RT4_GLSOLIDCOLORTEXTURE_H
#define RT4_GLSOLIDCOLORTEXTURE_H

#include "jvm/jvm.h"
#include "core/SecondaryNode.h"

namespace rt4 {

class GlSolidColorTexture : public SecondaryNode {
public:
    int textureSize = 0;
    int textureId = -1;
    int contextId{};

    explicit GlSolidColorTexture(int hsl);
    virtual ~GlSolidColorTexture();

    void finalize();
    void bind();
};

} // namespace rt4

#endif
