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
    RT4_NOT_PORTED("Shadow.<init>()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        int[] texIds = new int[1];
        gl.glGenTextures(1, texIds, 0);
        this.textureId = texIds[0];
        GlCleaner.onCardTexture += 16384;
        GlRenderer.setTextureId(this.textureId);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_CLAMP_TO_EDGE);
        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, GL2.GL_CLAMP_TO_EDGE);
    }
    */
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
    RT4_NOT_PORTED("Shadow.updateShadowTexture(SoftwareIndexedSprite, int, int)");
    /* Java:
    {
        byte[] src = sprite.pixels;
        int stride = sprite.width;
        int idx = offsetX * 128 + (offsetY * 128 + 1) * stride + 1;
        int hash = 0;
        int row;
        int col;
        for (row = -128; row < 0; row++) {
            hash = (hash << 8) - hash;
            for (col = -128; col < 0; col++) {
                if (src[idx++] != 0) {
                    hash++;
                }
            }
            idx += stride - 128;
        }
        if (hash == this.pixelHash) {
            return false;
        }
        this.pixelHash = hash;
        idx = offsetX * 128 + (offsetY * 128 + 1) * stride + 1;
        row = 0;
        for (col = -128; col < 0; col++) {
            for (int x = -128; x < 0; x++) {
                if (src[idx] == 0) {
                    int neighbors = 0;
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
                    pixels[row++] = (byte) (neighbors * 17);
                } else {
                    pixels[row++] = 68;
                }
                idx++;
            }
            idx += stride - 128;
        }
        GL2 gl = GlRenderer.gl;
        ByteBuffer texData = ByteBuffer.wrap(pixels);
        texData.limit(16384);
        GlRenderer.setTextureId(this.textureId);
        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_ALPHA, 128, 128, 0, GL2.GL_ALPHA, GL2.GL_UNSIGNED_BYTE, texData);
        return true;
    }
    */
}

// client!wm.b ()V
void Shadow::renderShadow() {
    RT4_NOT_PORTED("Shadow.renderShadow()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureId(this.textureId);
        if (this.vertexVbo == null) {
            if (GlRenderer.arbVboSupported) {
                gl.glBindBuffer(GL2.GL_ARRAY_BUFFER, 0);
            }
            gl.glInterleavedArrays(GL2.GL_T2F_V3F, 20, this.vertexBuffer);
            GlRenderer.normalArrayEnabled = false;
        } else {
            this.vertexVbo.bindArray();
            gl.glInterleavedArrays(GL2.GL_T2F_V3F, 20, 0L);
            GlRenderer.normalArrayEnabled = false;
        }
        if (this.indexVbo == null) {
            if (GlRenderer.arbVboSupported) {
                gl.glBindBuffer(GL2.GL_ELEMENT_ARRAY_BUFFER, 0);
            }
            gl.glDrawElements(GL2.GL_TRIANGLES, 384, GL2.GL_UNSIGNED_INT, this.indexBuffer);
        } else {
            this.indexVbo.bindElementArray();
            gl.glDrawElements(GL2.GL_TRIANGLES, 384, GL2.GL_UNSIGNED_INT, 0L);
        }
    }
    */
}

// static initializers, in Java's textual order
void Shadow::clinit() {
    pixels = jvm::JArray<jbyte>(16384);
}


} // namespace rt4
