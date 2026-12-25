#ifndef RT4_MATERIALRENDERER_H
#define RT4_MATERIALRENDERER_H

#include "jvm/jvm.h"

namespace rt4 {

class MaterialRenderer : public virtual jvm::JObject {
public:
    virtual ~MaterialRenderer();

    virtual void unbind() = 0;
    virtual void bind() = 0;
    virtual void setArgument(int argument) = 0;
    virtual int getFlags() = 0;
};

} // namespace rt4

#endif
