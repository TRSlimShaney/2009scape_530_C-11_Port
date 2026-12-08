// rt4/GlVertexBufferObject.java -> C++11. Hand-ported.
#ifndef RT4_GLVERTEXBUFFEROBJECT_H
#define RT4_GLVERTEXBUFFEROBJECT_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

// client!vi
class GlVertexBufferObject : public jvm::JObject {  // Java class
public:
    jint id{};  // client!vi.a I
    jint contextId{};  // client!vi.b I
    jint size{};  // client!vi.c I
    jboolean stream{};  // client!vi.d Z

    GlVertexBufferObject();  // client!vi.<init> ()V
    explicit GlVertexBufferObject(jboolean stream);  // client!vi.<init> (Z)V
    virtual ~GlVertexBufferObject();

    void updateArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);  // client!vi.a (Ljava/nio/ByteBuffer;)V
    void finalize();  // client!vi.finalize ()V
    void bindArray();  // client!vi.a ()V
    void setElementArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);  // client!vi.b (Ljava/nio/ByteBuffer;)V
    void bindElementArray();  // client!vi.b ()V
    void setArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer);  // client!vi.c (Ljava/nio/ByteBuffer;)V
};

} // namespace rt4

#endif
