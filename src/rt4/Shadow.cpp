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

jvm::JArray<int8_t> Shadow::pixels;

Shadow::Shadow() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<int> texIds = jvm::JArray<int>(1);
    gl->glGenTextures(1, texIds, 0);
    textureId = texIds[0];
    GlCleaner::onCardTexture += 16384;
    GlRenderer::setTextureId(textureId);
    gl->glTexParameteri(3553, 10241, 9729);
    gl->glTexParameteri(3553, 10240, 9729);
    gl->glTexParameteri(3553, 10242, 33071);
    gl->glTexParameteri(3553, 10243, 33071);
}

Shadow::~Shadow() {
}

void Shadow::buildShadowMesh(jvm::JArray<jvm::JArray<int> > heightmap, int tileX, int tileY) {
    jvm::Ref<Buffer> vtxBuf = jvm::jnew<Buffer>(1620);
    int x = 0;
    for (int y = 0; y <= 8; y++) {
        for (x = 0; x <= 8; x++) {
            if (GlRenderer::bigEndian) {
                vtxBuf->pFloat((float)x / 8.0f);
                vtxBuf->pFloat((float)y / 8.0f);
                vtxBuf->pFloat((float)(x * 128));
                vtxBuf->pFloat((float)heightmap[x + tileX][y + tileY]);
                vtxBuf->pFloat((float)(y * 128));
            } else {
                vtxBuf->gFloat((float)x / 8.0f);
                vtxBuf->gFloat((float)y / 8.0f);
                vtxBuf->gFloat((float)(x * 128));
                vtxBuf->gFloat((float)heightmap[x + tileX][y + tileY]);
                vtxBuf->gFloat((float)(y * 128));
            }
        }
    }
    if (GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> vtxData = jext::java_nio_ByteBuffer::wrap(vtxBuf->data, 0, vtxBuf->offset);
        vertexVbo = jvm::jnew<GlVertexBufferObject>();
        vertexVbo->setArrayBuffer(vtxData);
    } else {
        vertexBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(vtxBuf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        vertexBuffer->put(vtxBuf->data, 0, vtxBuf->offset);
        vertexBuffer->flip();
    }
    jvm::Ref<Buffer> idxBuf = jvm::jnew<Buffer>(1536);
    for (x = 0; x < 8; x++) {
        for (int col = 0; col < 8; col++) {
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
        indexVbo = jvm::jnew<GlVertexBufferObject>();
        indexVbo->setElementArrayBuffer(idxData);
    } else {
        indexBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq2 = jext::java_nio_ByteBuffer::allocateDirect(idxBuf->offset); return seq2->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        indexBuffer->put(idxBuf->data, 0, idxBuf->offset);
        indexBuffer->flip();
    }
}

bool Shadow::updateShadowTexture(jvm::Ref<SoftwareIndexedSprite> sprite, int offsetX, int offsetY) {
    jvm::JArray<int8_t> src = sprite->pixels;
    int stride = sprite->width;
    int idx = offsetX * 128 + (offsetY * 128 + 1) * stride + 1;
    int hash = 0;
    int row = 0;
    int col = 0;
    for (row = -128; row < 0; row++) {
        hash = (hash << 8) - hash;
        for (col = -128; col < 0; col++) {
            if (src[idx++] != 0) {
                hash++;
            }
        }
        idx += stride - 128;
    }
    if (hash == pixelHash) {
        return false;
    }
    pixelHash = hash;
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
                pixels[row++] = (int8_t)(neighbors * 17);
            } else {
                pixels[row++] = (int8_t)68;
            }
            idx++;
        }
        idx += stride - 128;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::Ref<jext::java_nio_ByteBuffer> texData = jext::java_nio_ByteBuffer::wrap(pixels);
    texData->limit(16384);
    GlRenderer::setTextureId(textureId);
    gl->glTexImage2D(3553, 0, 6406, 128, 128, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(texData));
    return true;
}

void Shadow::renderShadow() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureId(textureId);
    if (vertexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34962, 0);
        }
        gl->glInterleavedArrays(10791, 20, jvm::Ref<jext::java_nio_Buffer>(vertexBuffer));
        GlRenderer::normalArrayEnabled = false;
    } else {
        vertexVbo->bindArray();
        gl->glInterleavedArrays(10791, 20, INT64_C(0));
        GlRenderer::normalArrayEnabled = false;
    }
    if (indexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34963, 0);
        }
        gl->glDrawElements(4, 384, 5125, jvm::Ref<jext::java_nio_Buffer>(indexBuffer));
    } else {
        indexVbo->bindElementArray();
        gl->glDrawElements(4, 384, 5125, INT64_C(0));
    }
}

// static initializers, in Java's textual order
void Shadow::clinit() {
    pixels = jvm::JArray<int8_t>(16384);
}

} // namespace rt4
