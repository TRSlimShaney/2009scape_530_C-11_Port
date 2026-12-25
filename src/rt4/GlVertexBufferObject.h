#ifndef RT4_GLVERTEXBUFFEROBJECT_H
#define RT4_GLVERTEXBUFFEROBJECT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class GlVertexBufferObject : public jvm::JObject {
public:
    int id{};
    int contextId{};
    int size{};
    bool stream{};

    GlVertexBufferObject();
    explicit GlVertexBufferObject(bool stream);
    virtual ~GlVertexBufferObject();

    void updateArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);
    void finalize();
    void bindArray();
    void setElementArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);
    void bindElementArray();
    void setArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);
};

} // namespace rt4

#endif
