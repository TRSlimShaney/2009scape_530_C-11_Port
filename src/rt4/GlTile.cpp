// rt4/GlTile.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlTile.h"

#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlVertexBufferObject.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/IntUtils.h"
#include "rt4/MaterialManager.h"
#include "rt4/Node.h"
#include "rt4/Preferences.h"
#include "rt4/Rasteriser.h"
#include "rt4/TextureProvider.h"
#include "rt4/Tile.h"
#include "rt4/UnderwaterMaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlTile ----------------------------------------------------------------

jvm::Ref<jext::java_nio_ByteBuffer> GlTile::blendByteBuffer;
jvm::Ref<Buffer> GlTile::opaqueIndexBuffer;
jvm::Ref<Buffer> GlTile::blendIndexBuffer;
jvm::Ref<jext::java_nio_ByteBuffer> GlTile::opaqueByteBuffer;

// client!hg.<init> (IFZZI)V
GlTile::GlTile(jint texture, jfloat textureScale, jboolean blend, jboolean underwater, jint underwaterColor) {
    this->texture = texture;
    this->textureScale = textureScale;
    this->blend = blend;
    this->underwater = underwater;
    this->underwaterColor = underwaterColor;
}

GlTile::~GlTile() {
}

// client!hg.a ()V
void GlTile::resetStaticBuffers() {
    GlTile::opaqueIndexBuffer = nullptr;
    GlTile::blendIndexBuffer = nullptr;
    GlTile::opaqueByteBuffer = nullptr;
    GlTile::blendByteBuffer = nullptr;
}

// client!hg.b ()V
void GlTile::allocateBuffers() {
    this->vertexX = jvm::JArray<jint>(this->vertexCapacity);
    this->vertexY = jvm::JArray<jint>(this->vertexCapacity);
    this->vertexZ = jvm::JArray<jint>(this->vertexCapacity);
    if (this->underwater) {
        this->vertexUnderwaterCoord = jvm::JArray<jfloat>(this->vertexCapacity);
    }
    this->vertexColor = jvm::JArray<jint>(this->vertexCapacity);
    this->vertexNormalX = jvm::JArray<jfloat>(this->vertexCapacity);
    this->vertexNormalY = jvm::JArray<jfloat>(this->vertexCapacity);
    this->vertexNormalZ = jvm::JArray<jfloat>(this->vertexCapacity);
    this->faceTileX = jvm::JArray<jint>(this->faceCapacity);
    this->faceTileY = jvm::JArray<jint>(this->faceCapacity);
    this->facePlane = jvm::JArray<jint>(this->faceCapacity);
    this->faceVertexIndices = jvm::JArray<jvm::JArray<jint> >(this->faceCapacity);
    this->vertexDedup = jvm::jnew<HashTable>(IntUtils::clp2(this->vertexCapacity));
    if (this->blend) {
        this->faceBlendIndices = jvm::JArray<jvm::JArray<jint> >(this->faceCapacity);
        this->faceBlend = jvm::JArray<jboolean>(this->faceCapacity);
    }
}

// client!hg.a (IIIFFFIF)I
jint GlTile::addVertex(jint x, jint y, jint z, jfloat normalX, jfloat normalY, jfloat normalZ, jint color, jfloat underwaterCoord) {
    jlong dedupKey = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        dedupKey = (jlong)(x + (z << 16)) + ((jlong)color << 32);
        jvm::Ref<IntNode> existing = jvm::jcast<IntNode>(this->vertexDedup->get(dedupKey));
        if (existing != nullptr) {
            if (y < this->vertexY[existing->value]) {
                this->vertexY[existing->value] = y;
            }
            return existing->value;
        }
    }
    this->vertexX[this->vertexCount] = x;
    this->vertexY[this->vertexCount] = y;
    this->vertexZ[this->vertexCount] = z;
    if (this->underwater) {
        this->vertexUnderwaterCoord[this->vertexCount] = underwaterCoord;
    }
    this->vertexNormalX[this->vertexCount] = normalX;
    this->vertexNormalY[this->vertexCount] = normalY;
    this->vertexNormalZ[this->vertexCount] = normalZ;
    this->vertexColor[this->vertexCount] = color;
    if (dedupKey != INT64_C(0)) {
        this->vertexDedup->put(jvm::jnew<IntNode>(this->vertexCount), dedupKey);
    }
    return this->vertexCount++;
}

// client!hg.d ()V
void GlTile::uploadVertexData() {
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>((this->underwater ? 40 : 36) * this->vertexCount);
    for (jint i = 0; i < this->vertexCount; i++) {
        if (GlRenderer::bigEndian) {
            buf->pFloat((jfloat)this->vertexX[i]);
            buf->pFloat((jfloat)this->vertexY[i]);
            buf->pFloat((jfloat)this->vertexZ[i]);
            buf->p4(this->vertexColor[i]);
            buf->pFloat(this->vertexNormalX[i]);
            buf->pFloat(this->vertexNormalY[i]);
            buf->pFloat(this->vertexNormalZ[i]);
            buf->pFloat((jfloat)this->vertexX[i] / this->textureScale);
            buf->pFloat((jfloat)this->vertexZ[i] / this->textureScale);
            if (this->underwater) {
                buf->pFloat(this->vertexUnderwaterCoord[i]);
            }
        } else {
            buf->gFloat((jfloat)this->vertexX[i]);
            buf->gFloat((jfloat)this->vertexY[i]);
            buf->gFloat((jfloat)this->vertexZ[i]);
            buf->p4(this->vertexColor[i]);
            buf->gFloat(this->vertexNormalX[i]);
            buf->gFloat(this->vertexNormalY[i]);
            buf->gFloat(this->vertexNormalZ[i]);
            buf->gFloat((jfloat)this->vertexX[i] / this->textureScale);
            buf->gFloat((jfloat)this->vertexZ[i] / this->textureScale);
            if (this->underwater) {
                buf->gFloat(this->vertexUnderwaterCoord[i]);
            }
        }
    }
    if (GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> wrapped = jext::java_nio_ByteBuffer::wrap(buf->data, 0, buf->offset);
        this->vertexVbo = jvm::jnew<GlVertexBufferObject>();
        this->vertexVbo->setArrayBuffer(wrapped);
    } else {
        this->vertexByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(buf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        this->vertexByteBuffer->put(buf->data, 0, buf->offset);
        this->vertexByteBuffer->flip();
    }
    this->vertexX = nullptr;
    this->vertexY = nullptr;
    this->vertexZ = nullptr;
    this->vertexColor = nullptr;
    this->vertexNormalX = nullptr;
    this->vertexNormalY = nullptr;
    this->vertexNormalZ = nullptr;
    this->vertexDedup = nullptr;
    this->vertexUnderwaterCoord = nullptr;
}

// client!hg.a ([[[Lclient!bj;FZ)V
void GlTile::renderTiles(jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, jfloat depthLayer, jboolean depthOnly) {
    if ((GlTile::opaqueIndexBuffer == nullptr) || (GlTile::opaqueIndexBuffer->data.length() < this->opaqueIndexCount * 4)) {
        GlTile::opaqueIndexBuffer = jvm::jnew<Buffer>(this->opaqueIndexCount * 4);
    } else {
        GlTile::opaqueIndexBuffer->offset = 0;
    }
    if ((GlTile::blendIndexBuffer == nullptr) || (GlTile::blendIndexBuffer->data.length() < this->blendIndexCount * 4)) {
        GlTile::blendIndexBuffer = jvm::jnew<Buffer>(this->blendIndexCount * 4);
    } else {
        GlTile::blendIndexBuffer->offset = 0;
    }
    jint f = 0;
    jvm::Ref<Tile> tile;
    jvm::Ref<Buffer> targetBuffer;
    jvm::JArray<jint> vertexIndices;
    jvm::JArray<jint> blendIndices;
    jint j = 0;
    jint v = 0;
    if (GlRenderer::bigEndian) {
        for (f = 0; f < this->faceCount; f++) {
            tile = tiles[this->facePlane[f]][this->faceTileX[f]][this->faceTileY[f]];
            if (tile != nullptr && tile->visible) {
                vertexIndices = this->faceVertexIndices[f];
                if (this->blend) {
                    blendIndices = this->faceBlendIndices[f];
                    if (blendIndices != nullptr) {
                        for (j = 0; j < blendIndices.length(); j++) {
                            GlTile::blendIndexBuffer->p4(blendIndices[j]);
                        }
                    }
                    targetBuffer = this->faceBlend[f] ? GlTile::blendIndexBuffer : GlTile::opaqueIndexBuffer;
                } else {
                    targetBuffer = GlTile::opaqueIndexBuffer;
                }
                for (v = 1; v < vertexIndices.length() - 1; v++) {
                    targetBuffer->p4(vertexIndices[0]);
                    targetBuffer->p4(vertexIndices[v]);
                    targetBuffer->p4(vertexIndices[v + 1]);
                }
            }
        }
    } else {
        for (f = 0; f < this->faceCount; f++) {
            jvm::Borrowed<Tile> tile = tiles[this->facePlane[f]][this->faceTileX[f]][this->faceTileY[f]];
            if (tile != nullptr && tile->visible) {
                jvm::Borrowed<Buffer> targetBuffer;
                const jvm::JArray<jint>& vertexIndices = this->faceVertexIndices[f];
                if (this->blend) {
                    const jvm::JArray<jint>& blendIndices = this->faceBlendIndices[f];
                    if (blendIndices != nullptr) {
                        for (j = 0; j < blendIndices.length(); j++) {
                            GlTile::blendIndexBuffer->ip4(blendIndices[j]);
                        }
                    }
                    targetBuffer = this->faceBlend[f] ? GlTile::blendIndexBuffer : GlTile::opaqueIndexBuffer;
                } else {
                    targetBuffer = GlTile::opaqueIndexBuffer;
                }
                for (v = 1; v < vertexIndices.length() - 1; v++) {
                    targetBuffer->ip4(vertexIndices[0]);
                    targetBuffer->ip4(vertexIndices[v]);
                    targetBuffer->ip4(vertexIndices[v + 1]);
                }
            }
        }
    }
    if (GlTile::opaqueIndexBuffer->offset == 0 && GlTile::blendIndexBuffer->offset == 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if ((this->texture == -1) || depthOnly) {
        GlRenderer::setTextureId(-1);
        MaterialManager::setMaterial(0, 0);
    } else {
        Rasteriser::textureProvider->bindTexture(this->texture);
    }
    jint stride = this->underwater ? 40 : 36;
    if (this->vertexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34962, 0);
        }
        this->vertexByteBuffer->position(0);
        gl->glVertexPointer(3, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(this->vertexByteBuffer));
        this->vertexByteBuffer->position(12);
        gl->glColorPointer(4, 5121, stride, jvm::Ref<jext::java_nio_Buffer>(this->vertexByteBuffer));
        if (Preferences::highDetailLighting) {
            this->vertexByteBuffer->position(16);
            gl->glNormalPointer(5126, stride, jvm::Ref<jext::java_nio_Buffer>(this->vertexByteBuffer));
        }
        this->vertexByteBuffer->position(28);
        gl->glTexCoordPointer(2, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(this->vertexByteBuffer));
        if (this->underwater) {
            gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
            this->vertexByteBuffer->position(36);
            gl->glTexCoordPointer(1, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(this->vertexByteBuffer));
            gl->glClientActiveTexture(33984);
        }
    } else {
        this->vertexVbo->bindArray();
        gl->glVertexPointer(3, 5126, stride, INT64_C(0));
        gl->glColorPointer(4, 5121, stride, INT64_C(12));
        if (Preferences::highDetailLighting) {
            gl->glNormalPointer(5126, stride, INT64_C(16));
        }
        gl->glTexCoordPointer(2, 5126, stride, INT64_C(28));
        if (this->underwater) {
            gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
            gl->glTexCoordPointer(1, 5126, stride, INT64_C(36));
            gl->glClientActiveTexture(33984);
        }
    }
    if (GlRenderer::arbVboSupported) {
        gl->glBindBuffer(34963, 0);
    }
    if (GlTile::opaqueIndexBuffer->offset != 0) {
        if ((GlTile::opaqueByteBuffer == nullptr) || (GlTile::opaqueByteBuffer->capacity() < GlTile::opaqueIndexBuffer->offset)) {
            GlTile::opaqueByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(GlTile::opaqueIndexBuffer->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        } else {
            GlTile::opaqueByteBuffer->clear();
        }
        GlTile::opaqueByteBuffer->put(GlTile::opaqueIndexBuffer->data, 0, GlTile::opaqueIndexBuffer->offset);
        GlTile::opaqueByteBuffer->flip();
        GlRenderer::setDepthLayer(depthLayer);
        gl->glDrawElements(4, GlTile::opaqueIndexBuffer->offset / 4, 5125, jvm::Ref<jext::java_nio_Buffer>(GlTile::opaqueByteBuffer));
    }
    if (GlTile::blendIndexBuffer->offset == 0) {
        return;
    }
    if ((GlTile::blendByteBuffer == nullptr) || (GlTile::blendByteBuffer->capacity() < GlTile::blendIndexBuffer->offset)) {
        GlTile::blendByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq2 = jext::java_nio_ByteBuffer::allocateDirect(GlTile::blendIndexBuffer->offset); return seq2->order(jext::java_nio_ByteOrder::nativeOrder()); }();
    } else {
        GlTile::blendByteBuffer->clear();
    }
    GlTile::blendByteBuffer->put(GlTile::blendIndexBuffer->data, 0, GlTile::blendIndexBuffer->offset);
    GlTile::blendByteBuffer->flip();
    GlRenderer::setDepthLayer(depthLayer - 100.0f);
    GlRenderer::disableDepthMask();
    gl->glDrawElements(4, GlTile::blendIndexBuffer->offset / 4, 5125, jvm::Ref<jext::java_nio_Buffer>(GlTile::blendByteBuffer));
    GlRenderer::enableDepthMask();
}

// client!hg.a (III[I[IZ)I
jint GlTile::addFace(jint plane, jint tileX, jint tileY, jvm::JArray<jint> vertexIndices, jvm::JArray<jint> blendIndices, jboolean isBlend) {
    if (this->blend) {
        this->faceBlendIndices[this->faceCount] = blendIndices;
        this->faceBlend[this->faceCount] = isBlend;
        if (blendIndices != nullptr) {
            this->blendIndexCount += blendIndices.length();
        }
        if (isBlend) {
            this->blendIndexCount += (vertexIndices.length() - 2) * 3;
        } else {
            this->opaqueIndexCount += (vertexIndices.length() - 2) * 3;
        }
    } else {
        this->opaqueIndexCount += (vertexIndices.length() - 2) * 3;
    }
    this->facePlane[this->faceCount] = plane;
    this->faceTileX[this->faceCount] = tileX;
    this->faceTileY[this->faceCount] = tileY;
    this->faceVertexIndices[this->faceCount] = vertexIndices;
    return this->faceCount++;
}


} // namespace rt4
