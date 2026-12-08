// rt4/GlVertexBufferObject.java -> C++11. Hand-ported.
#include "rt4/GlVertexBufferObject.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlVertexBufferObject --------------------------------------------------

// client!vi.<init> ()V
GlVertexBufferObject::GlVertexBufferObject() : GlVertexBufferObject(false) {
}

// client!vi.<init> (Z)V
GlVertexBufferObject::GlVertexBufferObject(jboolean stream) {
    this->id = -1;
    this->size = 0;
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<jint> temp = jvm::JArray<jint>(1);
    gl->glGenBuffers(1, temp, 0);
    this->stream = stream;
    this->id = temp[0];
    this->contextId = GlCleaner::contextId;
}

GlVertexBufferObject::~GlVertexBufferObject() {
    GlVertexBufferObject::finalize();   // Java ran finalize() when the object became unreachable
}

// client!vi.a (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::updateArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    if (buffer->limit() <= this->size) {
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glBindBuffer(34962, this->id);
        // Not in Java: orphan the store (same size, no data) before rewriting it. Every animated
        // model is drawn through one stream VBO that is rewritten for each model. Without the
        // orphan, the NVIDIA driver here sometimes let the rewrite reach a draw still in flight
        // (game530-hd: some black dragon faces came out in the fog colour, depending on timing).
        // The new store holds exactly what Java's buffer holds after the sub-data call.
        gl->glBufferData(34962, (jlong)this->size, nullptr, this->stream ? 35040 : 35044);
        gl->glBufferSubData(34962, (jlong)0, (jlong)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer));
    } else {
        this->setArrayBuffer(buffer);
    }
}

// client!vi.finalize ()V
void GlVertexBufferObject::finalize() {
    if (this->id != -1) {
        GlCleaner::deleteBuffer(this->id, this->size, this->contextId);
        this->id = -1;
        this->size = 0;
    }
    (void)0;
}

// client!vi.a ()V
void GlVertexBufferObject::bindArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34962, this->id);
}

// client!vi.b (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::setElementArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34963, this->id);
    gl->glBufferData(34963, (jlong)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer), this->stream ? 35040 : 35044);
    GlCleaner::onCardGeometry += buffer->limit() - this->size;
    this->size = buffer->limit();
}

// client!vi.b ()V
void GlVertexBufferObject::bindElementArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34963, this->id);
}

// client!vi.c (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::setArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glBindBuffer(34962, this->id);
    gl->glBufferData(34962, (jlong)buffer->limit(), jvm::Ref<jext::java_nio_Buffer>(buffer), this->stream ? 35040 : 35044);
    GlCleaner::onCardGeometry += buffer->limit() - this->size;
    this->size = buffer->limit();
}


} // namespace rt4
