#include "rt4/GlVertexBufferObject.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

GlVertexBufferObject::GlVertexBufferObject() : GlVertexBufferObject(false) {
}

GlVertexBufferObject::GlVertexBufferObject(bool stream) {
    id = -1;
    size = 0;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<int> temp = jvm::JArray<int>(1);
    gl->glGenBuffers(1, temp, 0);
    this->stream = stream;
    id = temp[0];
    contextId = GlCleaner::contextId;
}

GlVertexBufferObject::~GlVertexBufferObject() {
    GlVertexBufferObject::finalize();   // Java ran finalize() when the object became unreachable
}

void GlVertexBufferObject::updateArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    if (buffer->limit() <= size) {
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glBindBuffer(34962, id);
        // Not in Java: orphan the store (same size, no data) before rewriting it. Every animated
        // model is drawn through one stream VBO that is rewritten for each model. Without the
        // orphan, the NVIDIA driver here sometimes let the rewrite reach a draw still in flight
        // (game530-hd: some black dragon faces came out in the fog colour, depending on timing).
        // The new store holds exactly what Java's buffer holds after the sub-data call.
        gl->glBufferData(34962, (int64_t)size, nullptr, stream ? 35040 : 35044);
        gl->glBufferSubData(34962, (int64_t)0, (int64_t)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer));
    } else {
        setArrayBuffer(buffer);
    }
}

void GlVertexBufferObject::finalize() {
    if (id != -1) {
        GlCleaner::deleteBuffer(id, size, contextId);
        id = -1;
        size = 0;
    }
    (void)0;
}

void GlVertexBufferObject::bindArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34962, id);
}

void GlVertexBufferObject::setElementArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34963, id);
    gl->glBufferData(34963, (int64_t)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer), stream ? 35040 : 35044);
    GlCleaner::onCardGeometry += buffer->limit() - size;
    size = buffer->limit();
}

void GlVertexBufferObject::bindElementArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34963, id);
}

void GlVertexBufferObject::setArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34962, id);
    gl->glBufferData(34962, (int64_t)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer), stream ? 35040 : 35044);
    GlCleaner::onCardGeometry += buffer->limit() - size;
    size = buffer->limit();
}

} // namespace rt4
