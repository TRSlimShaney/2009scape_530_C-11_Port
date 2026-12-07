// rt4/Shadow.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Shadow.h"

#include "rt4/Buffer.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlVertexBufferObject.h"
#include "rt4/IndexedSprite.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Shadow ----------------------------------------------------------------

jvm::JArray<jbyte> Shadow::pixels;

// client!wm.<init> ()V
Shadow::Shadow() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<jint> texIds = jvm::JArray<jint>(1);
    gl->glGenTextures(1, texIds, 0);
    this->textureId = texIds[0];
    GlCleaner::onCardTexture += 16384;
    GlRenderer::setTextureId(this->textureId);
    gl->glTexParameteri(3553, 10241, 9729);
    gl->glTexParameteri(3553, 10240, 9729);
    gl->glTexParameteri(3553, 10242, 33071);
    gl->glTexParameteri(3553, 10243, 33071);
}

Shadow::~Shadow() {
}

// client!wm.a ([[III)V
void Shadow::buildShadowMesh(jvm::JArray<jvm::JArray<jint> > heightmap, jint tileX, jint tileY) {
    jvm::Ref<Buffer> vtxBuf = jvm::jnew<Buffer>(1620);
    jint x = 0;
    for (jint y = 0; y <= 8; y++) {
        for (x = 0; x <= 8; x++) {
            if (GlRenderer::bigEndian) {
                vtxBuf->pFloat((jfloat)x / 8.0f);
                vtxBuf->pFloat((jfloat)y / 8.0f);
                vtxBuf->pFloat((jfloat)(x * 128));
                vtxBuf->pFloat((jfloat)heightmap[x + tileX][y + tileY]);
                vtxBuf->pFloat((jfloat)(y * 128));
            } else {
                vtxBuf->gFloat((jfloat)x / 8.0f);
                vtxBuf->gFloat((jfloat)y / 8.0f);
                vtxBuf->gFloat((jfloat)(x * 128));
                vtxBuf->gFloat((jfloat)heightmap[x + tileX][y + tileY]);
                vtxBuf->gFloat((jfloat)(y * 128));
            }
        }
    }
    if (GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> vtxData = jext::java_nio_ByteBuffer::wrap(vtxBuf->data, 0, vtxBuf->offset);
        this->vertexVbo = jvm::jnew<GlVertexBufferObject>();
        this->vertexVbo->setArrayBuffer(vtxData);
    } else {
        this->vertexBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(vtxBuf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        this->vertexBuffer->put(vtxBuf->data, 0, vtxBuf->offset);
        this->vertexBuffer->flip();
    }
    jvm::Ref<Buffer> idxBuf = jvm::jnew<Buffer>(1536);
    for (x = 0; x < 8; x++) {
        for (jint col = 0; col < 8; col++) {
            if (GlRenderer::bigEndian) {
                idxBuf->p4(col + (x + 1) * 9);
                idxBuf->p4(col + x * 9);
                idxBuf->p4(col + x * 9 + 1);
                idxBuf->p4(col + (x + 1) * 9);
                idxBuf->p4(col + x * 9 + 1);
                idxBuf->p4(col + (x + 1) * 9 + 1);
            } else {
                idxBuf->ip4(col + (x + 1) * 9);
                idxBuf->ip4(col + x * 9);
                idxBuf->ip4(col + x * 9 + 1);
                idxBuf->ip4(col + (x + 1) * 9);
                idxBuf->ip4(col + x * 9 + 1);
                idxBuf->ip4(col + (x + 1) * 9 + 1);
            }
        }
    }
    if (GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> idxData = jext::java_nio_ByteBuffer::wrap(idxBuf->data, 0, idxBuf->offset);
        this->indexVbo = jvm::jnew<GlVertexBufferObject>();
        this->indexVbo->setElementArrayBuffer(idxData);
    } else {
        this->indexBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq2 = jext::java_nio_ByteBuffer::allocateDirect(idxBuf->offset); return seq2->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        this->indexBuffer->put(idxBuf->data, 0, idxBuf->offset);
        this->indexBuffer->flip();
    }
}

// client!wm.a (Lclient!ek;II)Z
jboolean Shadow::updateShadowTexture(jvm::Ref<SoftwareIndexedSprite> sprite, jint offsetX, jint offsetY) {
    jvm::JArray<jbyte> src = sprite->pixels;
    jint stride = sprite->width;
    jint idx = offsetX * 128 + (offsetY * 128 + 1) * stride + 1;
    jint hash = 0;
    jint row = 0;
    jint col = 0;
    for (row = -128; row < 0; row++) {
        hash = (hash << 8) - hash;
        for (col = -128; col < 0; col++) {
            if (src[idx++] != 0) {
                hash++;
            }
        }
        idx += stride - 128;
    }
    if (hash == this->pixelHash) {
        return false;
    }
    this->pixelHash = hash;
    idx = offsetX * 128 + (offsetY * 128 + 1) * stride + 1;
    row = 0;
    for (col = -128; col < 0; col++) {
        for (jint x = -128; x < 0; x++) {
            if (src[idx] == 0) {
                jint neighbors = 0;
                if (src[idx - 1] != 0) {
                    neighbors++;
                }
                if (src[idx + 1] != 0) {
                    neighbors++;
                }
                if (src[idx - stride] != 0) {
                    neighbors++;
                }
                if (src[idx + stride] != 0) {
                    neighbors++;
                }
                Shadow::pixels[row++] = (jbyte)(neighbors * 17);
            } else {
                Shadow::pixels[row++] = (jbyte)68;
            }
            idx++;
        }
        idx += stride - 128;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::Ref<jext::java_nio_ByteBuffer> texData = jext::java_nio_ByteBuffer::wrap(Shadow::pixels);
    texData->limit(16384);
    GlRenderer::setTextureId(this->textureId);
    gl->glTexImage2D(3553, 0, 6406, 128, 128, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(texData));
    return true;
}

// client!wm.b ()V
void Shadow::renderShadow() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(this->textureId);
    if (this->vertexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34962, 0);
        }
        gl->glInterleavedArrays(10791, 20, jvm::Ref<jext::java_nio_Buffer>(this->vertexBuffer));
        GlRenderer::normalArrayEnabled = false;
    } else {
        this->vertexVbo->bindArray();
        gl->glInterleavedArrays(10791, 20, INT64_C(0));
        GlRenderer::normalArrayEnabled = false;
    }
    if (this->indexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34963, 0);
        }
        gl->glDrawElements(4, 384, 5125, jvm::Ref<jext::java_nio_Buffer>(this->indexBuffer));
    } else {
        this->indexVbo->bindElementArray();
        gl->glDrawElements(4, 384, 5125, INT64_C(0));
    }
}

// static initializers, in Java's textual order
void Shadow::clinit() {
    pixels = jvm::JArray<jbyte>(16384);
}


} // namespace rt4
