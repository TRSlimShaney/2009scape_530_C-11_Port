#ifndef RT4_GLBUFFER_H
#define RT4_GLBUFFER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject;

class GlBuffer : public jvm::JObject {
public:
    jvm::Ref<GlVertexBufferObject> vbo;
    jvm::Ref<jext::java_nio_ByteBuffer> buffer;
    bool valid = false;
    int pointer = 0;
    int stride = 0;

    GlBuffer();
    virtual ~GlBuffer();

};

} // namespace rt4

#endif
