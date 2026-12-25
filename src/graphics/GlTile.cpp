#include "graphics/GlTile.h"

#include "config/Preferences.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/Node.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlVertexBufferObject.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "graphics/TextureProvider.h"
#include "graphics/UnderwaterMaterialRenderer.h"
#include "world/Tile.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<jext::java_nio_ByteBuffer> GlTile::blendByteBuffer;
Ref<Buffer> GlTile::opaqueIndexBuffer;
Ref<Buffer> GlTile::blendIndexBuffer;
Ref<jext::java_nio_ByteBuffer> GlTile::opaqueByteBuffer;

GlTile::GlTile(int texture, float textureScale, bool blend, bool underwater, int underwaterColor) {
    this->texture = texture;
    this->textureScale = textureScale;
    this->blend = blend;
    this->underwater = underwater;
    this->underwaterColor = underwaterColor;
}

GlTile::~GlTile() = default;

void GlTile::resetStaticBuffers() {
    opaqueIndexBuffer = nullptr;
    blendIndexBuffer = nullptr;
    opaqueByteBuffer = nullptr;
    blendByteBuffer = nullptr;
}

void GlTile::allocateBuffers() {
    vertexX = JArray<int>(vertexCapacity);
    vertexY = JArray<int>(vertexCapacity);
    vertexZ = JArray<int>(vertexCapacity);
    if (underwater) {
        vertexUnderwaterCoord = JArray<float>(vertexCapacity);
    }
    vertexColor = JArray<int>(vertexCapacity);
    vertexNormalX = JArray<float>(vertexCapacity);
    vertexNormalY = JArray<float>(vertexCapacity);
    vertexNormalZ = JArray<float>(vertexCapacity);
    faceTileX = JArray<int>(faceCapacity);
    faceTileY = JArray<int>(faceCapacity);
    facePlane = JArray<int>(faceCapacity);
    faceVertexIndices = JArray<JArray<int>>(faceCapacity);
    vertexDedup = jnew<HashTable>(IntUtils::clp2(vertexCapacity));
    if (blend) {
        faceBlendIndices = JArray<JArray<int>>(faceCapacity);
        faceBlend = JArray<bool>(faceCapacity);
    }
}

int GlTile::addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float underwaterCoord) {
    int64_t dedupKey = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        dedupKey = (int64_t)(x + (z << 16)) + ((int64_t)color << 32);
        Ref<IntNode> existing = jcast<IntNode>(vertexDedup->get(dedupKey));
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
        vertexDedup->put(jnew<IntNode>(vertexCount), dedupKey);
    }
    return vertexCount++;
}

void GlTile::uploadVertexData() {
    Ref<Buffer> buf = jnew<Buffer>((underwater ? 40 : 36) * vertexCount);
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
        Ref<jext::java_nio_ByteBuffer> wrapped = jext::java_nio_ByteBuffer::wrap(buf->data, 0, buf->offset);
        vertexVbo = jnew<GlVertexBufferObject>();
        vertexVbo->setArrayBuffer(wrapped);
    } else {
        vertexByteBuffer = [&]() -> Ref<jext::java_nio_ByteBuffer> { Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(buf->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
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

void GlTile::renderTiles(JArray<JArray<JArray<Ref<Tile>>>> tiles, float depthLayer, bool depthOnly) {
    if ((opaqueIndexBuffer == nullptr) || (opaqueIndexBuffer->data.length() < opaqueIndexCount * 4)) {
        opaqueIndexBuffer = jnew<Buffer>(opaqueIndexCount * 4);
    } else {
        opaqueIndexBuffer->offset = 0;
    }
    if ((blendIndexBuffer == nullptr) || (blendIndexBuffer->data.length() < blendIndexCount * 4)) {
        blendIndexBuffer = jnew<Buffer>(blendIndexCount * 4);
    } else {
        blendIndexBuffer->offset = 0;
    }
    int f = 0;
    Ref<Tile> tile;
    Ref<Buffer> targetBuffer;
    JArray<int> vertexIndices;
    JArray<int> blendIndices;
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
            Borrowed<Tile> tile = tiles[facePlane[f]][faceTileX[f]][faceTileY[f]];
            if (tile != nullptr && tile->visible) {
                Borrowed<Buffer> targetBuffer;
                const JArray<int>& vertexIndices = faceVertexIndices[f];
                if (blend) {
                    const JArray<int>& blendIndices = faceBlendIndices[f];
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
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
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
        gl->glVertexPointer(3, 5126, stride, Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        vertexByteBuffer->position(12);
        gl->glColorPointer(4, 5121, stride, Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        if (Preferences::highDetailLighting) {
            vertexByteBuffer->position(16);
            gl->glNormalPointer(5126, stride, Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        }
        vertexByteBuffer->position(28);
        gl->glTexCoordPointer(2, 5126, stride, Ref<jext::java_nio_Buffer>(vertexByteBuffer));
        if (underwater) {
            gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
            vertexByteBuffer->position(36);
            gl->glTexCoordPointer(1, 5126, stride, Ref<jext::java_nio_Buffer>(vertexByteBuffer));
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
            opaqueByteBuffer = [&]() -> Ref<jext::java_nio_ByteBuffer> { Ref<jext::java_nio_ByteBuffer> seq1 = jext::java_nio_ByteBuffer::allocateDirect(opaqueIndexBuffer->offset); return seq1->order(jext::java_nio_ByteOrder::nativeOrder()); }();
        } else {
            opaqueByteBuffer->clear();
        }
        opaqueByteBuffer->put(opaqueIndexBuffer->data, 0, opaqueIndexBuffer->offset);
        opaqueByteBuffer->flip();
        GlRenderer::setDepthLayer(depthLayer);
        gl->glDrawElements(4, opaqueIndexBuffer->offset / 4, 5125, Ref<jext::java_nio_Buffer>(opaqueByteBuffer));
    }
    if (blendIndexBuffer->offset == 0) {
        return;
    }
    if ((blendByteBuffer == nullptr) || (blendByteBuffer->capacity() < blendIndexBuffer->offset)) {
        blendByteBuffer = [&]() -> Ref<jext::java_nio_ByteBuffer> { Ref<jext::java_nio_ByteBuffer> seq2 = jext::java_nio_ByteBuffer::allocateDirect(blendIndexBuffer->offset); return seq2->order(jext::java_nio_ByteOrder::nativeOrder()); }();
    } else {
        blendByteBuffer->clear();
    }
    blendByteBuffer->put(blendIndexBuffer->data, 0, blendIndexBuffer->offset);
    blendByteBuffer->flip();
    GlRenderer::setDepthLayer(depthLayer - 100.0f);
    GlRenderer::disableDepthMask();
    gl->glDrawElements(4, blendIndexBuffer->offset / 4, 5125, Ref<jext::java_nio_Buffer>(blendByteBuffer));
    GlRenderer::enableDepthMask();
}

int GlTile::addFace(int plane, int tileX, int tileY, JArray<int> vertexIndices, JArray<int> blendIndices, bool isBlend) {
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
