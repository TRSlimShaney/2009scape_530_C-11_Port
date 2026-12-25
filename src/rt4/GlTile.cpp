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

jvm::Ref<jext::java_nio_ByteBuffer> GlTile::blendByteBuffer;
jvm::Ref<Buffer> GlTile::opaqueIndexBuffer;
jvm::Ref<Buffer> GlTile::blendIndexBuffer;
jvm::Ref<jext::java_nio_ByteBuffer> GlTile::opaqueByteBuffer;

GlTile::GlTile(int texture, float textureScale, bool blend, bool underwater, int underwaterColor) {
    this->texture = texture;
    this->textureScale = textureScale;
    this->blend = blend;
    this->underwater = underwater;
    this->underwaterColor = underwaterColor;
}

GlTile::~GlTile() {
}

void GlTile::resetStaticBuffers() {
    opaqueIndexBuffer = nullptr;
    blendIndexBuffer = nullptr;
    opaqueByteBuffer = nullptr;
    blendByteBuffer = nullptr;
}

void GlTile::allocateBuffers() {
    vertexX = jvm::JArray<int>(vertexCapacity);
    vertexY = jvm::JArray<int>(vertexCapacity);
    vertexZ = jvm::JArray<int>(vertexCapacity);
    if (underwater) {
        vertexUnderwaterCoord = jvm::JArray<float>(vertexCapacity);
    }
    vertexColor = jvm::JArray<int>(vertexCapacity);
    vertexNormalX = jvm::JArray<float>(vertexCapacity);
    vertexNormalY = jvm::JArray<float>(vertexCapacity);
    vertexNormalZ = jvm::JArray<float>(vertexCapacity);
    faceTileX = jvm::JArray<int>(faceCapacity);
    faceTileY = jvm::JArray<int>(faceCapacity);
    facePlane = jvm::JArray<int>(faceCapacity);
    faceVertexIndices = jvm::JArray<jvm::JArray<int> >(faceCapacity);
    vertexDedup = jvm::jnew<HashTable>(IntUtils::clp2(vertexCapacity));
    if (blend) {
        faceBlendIndices = jvm::JArray<jvm::JArray<int> >(faceCapacity);
        faceBlend = jvm::JArray<bool>(faceCapacity);
    }
}

int GlTile::addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float underwaterCoord) {
    int64_t dedupKey = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        dedupKey = (int64_t)(x + (z << 16)) + ((int64_t)color << 32);
        jvm::Ref<IntNode> existing = jvm::jcast<IntNode>(vertexDedup->get(dedupKey));
        if (existing != nullptr) {
            if (y < vertexY[existing->value]) {
                vertexY[existing->value] = y;
            }
            return existing->value;
        }
    }
    vertexX[vertexCount] = x;
    vertexY[vertexCount] = y;
    vertexZ[vertexCount] = z;
    if (underwater) {
        vertexUnderwaterCoord[vertexCount] = underwaterCoord;
    }
    vertexNormalX[vertexCount] = normalX;
    vertexNormalY[vertexCount] = normalY;
    vertexNormalZ[vertexCount] = normalZ;
    vertexColor[vertexCount] = color;
    if (dedupKey != INT64_C(0)) {
        vertexDedup->put(jvm::jnew<IntNode>(vertexCount), dedupKey);
    }
    return vertexCount++;
}

void GlTile::uploadVertexData() {
    jvm::Ref<Buffer> buf = jvm::jnew<Buffer>((underwater ? 40 : 36) * vertexCount);
    for (int i = 0; i < vertexCount; i++) {
        if (GlRenderer::bigEndian) {
            buf->pFloat((float)vertexX[i]);
            buf->pFloat((float)vertexY[i]);
            buf->pFloat((float)vertexZ[i]);
            buf->p4(vertexColor[i]);
            buf->pFloat(vertexNormalX[i]);
            buf->pFloat(vertexNormalY[i]);
            buf->pFloat(vertexNormalZ[i]);
            buf->pFloat((float)vertexX[i] / textureScale);
            buf->pFloat((float)vertexZ[i] / textureScale);
            if (underwater) {
                buf->pFloat(vertexUnderwaterCoord[i]);
            }
        } else {
            buf->gFloat((float)vertexX[i]);
            buf->gFloat((float)vertexY[i]);
            buf->gFloat((float)vertexZ[i]);
            buf->p4(vertexColor[i]);
            buf->gFloat(vertexNormalX[i]);
            buf->gFloat(vertexNormalY[i]);
            buf->gFloat(vertexNormalZ[i]);
            buf->gFloat((float)vertexX[i] / textureScale);
            buf->gFloat((float)vertexZ[i] / textureScale);
            if (underwater) {
                buf->gFloat(vertexUnderwaterCoord[i]);
            }
        }
    }
    if (GlRenderer::arbVboSupported) {
        jvm::Ref<jext::java_nio_ByteBuffer> wrapped = jext::java_nio_ByteBuffer::wrap(buf->data, 0, buf->offset);
        vertexVbo = jvm::jnew<GlVertexBufferObject>();
        vertexVbo->setArrayBuffer(wrapped);
    } else {
        vertexByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(buf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        vertexByteBuffer->put(buf->data, 0, buf->offset);
        vertexByteBuffer->flip();
    }
    vertexX = nullptr;
    vertexY = nullptr;
    vertexZ = nullptr;
    vertexColor = nullptr;
    vertexNormalX = nullptr;
    vertexNormalY = nullptr;
    vertexNormalZ = nullptr;
    vertexDedup = nullptr;
    vertexUnderwaterCoord = nullptr;
}

void GlTile::renderTiles(jvm::JArray<jvm::JArray<jvm::JArray<jvm::Ref<Tile> > > > tiles, float depthLayer, bool depthOnly) {
    if ((opaqueIndexBuffer == nullptr) || (opaqueIndexBuffer->data.length() < opaqueIndexCount * 4)) {
        opaqueIndexBuffer = jvm::jnew<Buffer>(opaqueIndexCount * 4);
    } else {
        opaqueIndexBuffer->offset = 0;
    }
    if ((blendIndexBuffer == nullptr) || (blendIndexBuffer->data.length() < blendIndexCount * 4)) {
        blendIndexBuffer = jvm::jnew<Buffer>(blendIndexCount * 4);
    } else {
        blendIndexBuffer->offset = 0;
    }
    int f = 0;
    jvm::Ref<Tile> tile;
    jvm::Ref<Buffer> targetBuffer;
    jvm::JArray<int> vertexIndices;
    jvm::JArray<int> blendIndices;
    int j = 0;
    int v = 0;
    if (GlRenderer::bigEndian) {
        for (f = 0; f < faceCount; f++) {
            tile = tiles[facePlane[f]][faceTileX[f]][faceTileY[f]];
            if (tile != nullptr && tile->visible) {
                vertexIndices = faceVertexIndices[f];
                if (blend) {
                    blendIndices = faceBlendIndices[f];
                    if (blendIndices != nullptr) {
                        for (j = 0; j < blendIndices.length(); j++) {
                            blendIndexBuffer->p4(blendIndices[j]);
                        }
                    }
                    targetBuffer = faceBlend[f] ? blendIndexBuffer : opaqueIndexBuffer;
                } else {
                    targetBuffer = opaqueIndexBuffer;
                }
                for (v = 1; v < vertexIndices.length() - 1; v++) {
                    targetBuffer->p4(vertexIndices[0]);
                    targetBuffer->p4(vertexIndices[v]);
                    targetBuffer->p4(vertexIndices[v + 1]);
                }
            }
        }
    } else {
        for (f = 0; f < faceCount; f++) {
            jvm::Borrowed<Tile> tile = tiles[facePlane[f]][faceTileX[f]][faceTileY[f]];
            if (tile != nullptr && tile->visible) {
                jvm::Borrowed<Buffer> targetBuffer;
                const jvm::JArray<int>& vertexIndices = faceVertexIndices[f];
                if (blend) {
                    const jvm::JArray<int>& blendIndices = faceBlendIndices[f];
                    if (blendIndices != nullptr) {
                        for (j = 0; j < blendIndices.length(); j++) {
                            blendIndexBuffer->ip4(blendIndices[j]);
                        }
                    }
                    targetBuffer = faceBlend[f] ? blendIndexBuffer : opaqueIndexBuffer;
                } else {
                    targetBuffer = opaqueIndexBuffer;
                }
                for (v = 1; v < vertexIndices.length() - 1; v++) {
                    targetBuffer->ip4(vertexIndices[0]);
                    targetBuffer->ip4(vertexIndices[v]);
                    targetBuffer->ip4(vertexIndices[v + 1]);
                }
            }
        }
    }
    if (opaqueIndexBuffer->offset == 0 && GlTile::blendIndexBuffer->offset == 0) {
        return;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if ((texture == -1) || depthOnly) {
        GlRenderer::setTextureId(-1);
        MaterialManager::setMaterial(0, 0);
    } else {
        Rasteriser::textureProvider->bindTexture(texture);
    }
    int stride = underwater ? 40 : 36;
    if (vertexVbo == nullptr) {
        if (GlRenderer::arbVboSupported) {
            gl->glBindBuffer(34962, 0);
        }
        vertexByteBuffer->position(0);
        gl->glVertexPointer(3, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        vertexByteBuffer->position(12);
        gl->glColorPointer(4, 5121, stride, jvm::Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        if (Preferences::highDetailLighting) {
            vertexByteBuffer->position(16);
            gl->glNormalPointer(5126, stride, jvm::Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        }
        vertexByteBuffer->position(28);
        gl->glTexCoordPointer(2, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        if (underwater) {
            gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
            vertexByteBuffer->position(36);
            gl->glTexCoordPointer(1, 5126, stride, jvm::Ref<jext::java_nio_Buffer>(vertexByteBuffer));
            gl->glClientActiveTexture(33984);
        }
    } else {
        vertexVbo->bindArray();
        gl->glVertexPointer(3, 5126, stride, INT64_C(0));
        gl->glColorPointer(4, 5121, stride, INT64_C(12));
        if (Preferences::highDetailLighting) {
            gl->glNormalPointer(5126, stride, INT64_C(16));
        }
        gl->glTexCoordPointer(2, 5126, stride, INT64_C(28));
        if (underwater) {
            gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
            gl->glTexCoordPointer(1, 5126, stride, INT64_C(36));
            gl->glClientActiveTexture(33984);
        }
    }
    if (GlRenderer::arbVboSupported) {
        gl->glBindBuffer(34963, 0);
    }
    if (opaqueIndexBuffer->offset != 0) {
        if ((opaqueByteBuffer == nullptr) || (opaqueByteBuffer->capacity() < opaqueIndexBuffer->offset)) {
            opaqueByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(opaqueIndexBuffer->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        } else {
            opaqueByteBuffer->clear();
        }
        opaqueByteBuffer->put(opaqueIndexBuffer->data, 0, opaqueIndexBuffer->offset);
        opaqueByteBuffer->flip();
        GlRenderer::setDepthLayer(depthLayer);
        gl->glDrawElements(4, opaqueIndexBuffer->offset / 4, 5125, jvm::Ref<jext::java_nio_Buffer>(opaqueByteBuffer));
    }
    if (blendIndexBuffer->offset == 0) {
        return;
    }
    if ((blendByteBuffer == nullptr) || (blendByteBuffer->capacity() < blendIndexBuffer->offset)) {
        blendByteBuffer = [&]() -> jvm::Ref<jext::java_nio_ByteBuffer> { jvm::Ref<jext::java_nio_ByteBuffer> seq2 = jext::java_nio_ByteBuffer::allocateDirect(blendIndexBuffer->offset); return seq2->order(jext::java_nio_ByteOrder::nativeOrder()); }();
    } else {
        blendByteBuffer->clear();
    }
    blendByteBuffer->put(blendIndexBuffer->data, 0, blendIndexBuffer->offset);
    blendByteBuffer->flip();
    GlRenderer::setDepthLayer(depthLayer - 100.0f);
    GlRenderer::disableDepthMask();
    gl->glDrawElements(4, blendIndexBuffer->offset / 4, 5125, jvm::Ref<jext::java_nio_Buffer>(blendByteBuffer));
    GlRenderer::enableDepthMask();
}

int GlTile::addFace(int plane, int tileX, int tileY, jvm::JArray<int> vertexIndices, jvm::JArray<int> blendIndices, bool isBlend) {
    if (blend) {
        faceBlendIndices[faceCount] = blendIndices;
        faceBlend[faceCount] = isBlend;
        if (blendIndices != nullptr) {
            blendIndexCount += blendIndices.length();
        }
        if (isBlend) {
            blendIndexCount += (vertexIndices.length() - 2) * 3;
        } else {
            opaqueIndexCount += (vertexIndices.length() - 2) * 3;
        }
    } else {
        opaqueIndexCount += (vertexIndices.length() - 2) * 3;
    }
    facePlane[faceCount] = plane;
    faceTileX[faceCount] = tileX;
    faceTileY[faceCount] = tileY;
    faceVertexIndices[faceCount] = vertexIndices;
    return faceCount++;
}

} // namespace rt4
