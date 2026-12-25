#ifndef RT4_UNLITMATERIALRENDERER_H
#define RT4_UNLITMATERIALRENDERER_H

#include "jvm/jvm.h"
#include "graphics/MaterialRenderer.h"

namespace rt4 {

class UnlitMaterialRenderer : public MaterialRenderer {
public:
    virtual void bind() override;
    virtual int getFlags() override;
    virtual void setArgument(int argument) override;
    virtual void unbind() override;
};

} // namespace rt4

#endif
