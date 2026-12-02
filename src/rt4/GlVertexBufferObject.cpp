// rt4/GlVertexBufferObject.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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
    RT4_NOT_PORTED("GlVertexBufferObject.<init>(boolean)");
    /* Java:
    {
        this.id = -1;
        this.size = 0;
        GL2 gl = GlRenderer.gl;
        int[] temp = new int[1];
        gl.glGenBuffers(1, temp, 0);
        this.stream = stream;
        this.id = temp[0];
        this.contextId = GlCleaner.contextId;
    }
    */
}

GlVertexBufferObject::~GlVertexBufferObject() {
}

// client!vi.a (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::updateArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    RT4_NOT_PORTED("GlVertexBufferObject.updateArrayBuffer(ByteBuffer)");
    /* Java:
    {
        if (buffer.limit() <= this.size) {
            GL2 gl = GlRenderer.gl;
            gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, this.id);
            gl.glBufferSubData(GL2.GL_ARRAY_BUFFER, 0, buffer.limit(), buffer);
        } else {
            this.setArrayBuffer(buffer);
        }
    }
    */
}

// client!vi.finalize ()V
void GlVertexBufferObject::finalize() {
    RT4_NOT_PORTED("GlVertexBufferObject.finalize()");
    /* Java:
    {
        if (this.id != -1) {
            GlCleaner.deleteBuffer(this.id, this.size, this.contextId);
            this.id = -1;
            this.size = 0;
        }
        super.finalize();
    }
    */
}

// client!vi.a ()V
void GlVertexBufferObject::bindArray() {
    RT4_NOT_PORTED("GlVertexBufferObject.bindArray()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, this.id);
    }
    */
}

// client!vi.b (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::setElementArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    RT4_NOT_PORTED("GlVertexBufferObject.setElementArrayBuffer(ByteBuffer)");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glBindBuffer(GL2.GL_ELEMENT_ARRAY_BUFFER, this.id);
        gl.glBufferData(GL2.GL_ELEMENT_ARRAY_BUFFER, buffer.limit(), buffer, this.stream ? GL2.GL_STREAM_DRAW : GL2.GL_STATIC_DRAW);
        GlCleaner.onCardGeometry += buffer.limit() - this.size;
        this.size = buffer.limit();
    }
    */
}

// client!vi.b ()V
void GlVertexBufferObject::bindElementArray() {
    RT4_NOT_PORTED("GlVertexBufferObject.bindElementArray()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glBindBuffer(GL2.GL_ELEMENT_ARRAY_BUFFER, this.id);
    }
    */
}

// client!vi.c (Ljava/nio/ByteBuffer;)V
void GlVertexBufferObject::setArrayBuffer(jvm::Ref<jext::java_nio_ByteBuffer> buffer) {
    RT4_NOT_PORTED("GlVertexBufferObject.setArrayBuffer(ByteBuffer)");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, this.id);
        gl.glBufferData(GL2.GL_ARRAY_BUFFER, buffer.limit(), buffer, this.stream ? GL2.GL_STREAM_DRAW : GL2.GL_STATIC_DRAW);
        GlCleaner.onCardGeometry += buffer.limit() - this.size;
        this.size = buffer.limit();
    }
    */
}


} // namespace rt4
