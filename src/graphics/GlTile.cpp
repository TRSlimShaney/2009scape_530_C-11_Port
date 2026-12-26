#include "graphics/GlTile.h"

#include "config/Preferences.h"
#include "core/Buffer.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/IntUtils.h"
#include "core/Node.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlBuffer.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "graphics/TextureProvider.h"
#include "graphics/UnderwaterMaterialRenderer.h"
#include "world/Tile.h"
#include "platform/OpenGL.h"

namespace rt4 {

Ref<Buffer> GlTile::opaqueIndexBuffer;
Ref<Buffer> GlTile::blendIndexBuffer;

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
}

void GlTile::allocateBuffers() {
    vertexX = Array<int>(vertexCapacity);
    vertexY = Array<int>(vertexCapacity);
    vertexZ = Array<int>(vertexCapacity);
    if (underwater) {
        vertexUnderwaterCoord = Array<float>(vertexCapacity);
    }
    vertexColor = Array<int>(vertexCapacity);
    vertexNormalX = Array<float>(vertexCapacity);
    vertexNormalY = Array<float>(vertexCapacity);
    vertexNormalZ = Array<float>(vertexCapacity);
    faceTileX = Array<int>(faceCapacity);
    faceTileY = Array<int>(faceCapacity);
    facePlane = Array<int>(faceCapacity);
    faceVertexIndices = Array<Array<int>>(faceCapacity);
    vertexDedup = makeRef<HashTable<IntNode>>(ints::roundUpToPowerOf2(vertexCapacity));
    if (blend) {
        faceBlendIndices = Array<Array<int>>(faceCapacity);
        faceBlend = Array<bool>(faceCapacity);
    }
}

int GlTile::addVertex(int x, int y, int z, float normalX, float normalY, float normalZ, int color, float underwaterCoord) {
    int64_t dedupKey = INT64_C(0);
    if (((x & 0x7F) == 0) || ((z & 0x7F) == 0)) {
        dedupKey = (int64_t)(x + (z << 16)) + ((int64_t)color << 32);
        Ref<IntNode> existing = vertexDedup->get(dedupKey);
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
        vertexDedup->put(makeRef<IntNode>(vertexCount), dedupKey);
    }
    return vertexCount++;
}

void GlTile::uploadVertexData() {
    Ref<Buffer> buf = makeRef<Buffer>((underwater ? 40 : 36) * vertexCount);
    for (int i = 0; i < vertexCount; i++) {
        buf->ipFloat((float)vertexX[i]);
        buf->ipFloat((float)vertexY[i]);
        buf->ipFloat((float)vertexZ[i]);
        buf->p4(vertexColor[i]);
        buf->ipFloat(vertexNormalX[i]);
        buf->ipFloat(vertexNormalY[i]);
        buf->ipFloat(vertexNormalZ[i]);
        buf->ipFloat((float)vertexX[i] / textureScale);
        buf->ipFloat((float)vertexZ[i] / textureScale);
        if (underwater) {
            buf->ipFloat(vertexUnderwaterCoord[i]);
        }
    }
    vertexBuffer = makeRef<GlBuffer>();
    vertexBuffer->upload(buf->data, buf->offset);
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

void GlTile::renderTiles(Array<Array<Array<Ref<Tile>>>> tiles, float depthLayer, bool depthOnly) {
    if ((opaqueIndexBuffer == nullptr) || (opaqueIndexBuffer->data.length() < opaqueIndexCount * 4)) {
        opaqueIndexBuffer = makeRef<Buffer>(opaqueIndexCount * 4);
    } else {
        opaqueIndexBuffer->offset = 0;
    }
    if ((blendIndexBuffer == nullptr) || (blendIndexBuffer->data.length() < blendIndexCount * 4)) {
        blendIndexBuffer = makeRef<Buffer>(blendIndexCount * 4);
    } else {
        blendIndexBuffer->offset = 0;
    }
    int f = 0;
    int j = 0;
    int v = 0;
    for (f = 0; f < faceCount; f++) {
        Borrowed<Tile> tile = tiles[facePlane[f]][faceTileX[f]][faceTileY[f]];
        if (tile != nullptr && tile->visible) {
            Borrowed<Buffer> targetBuffer;
            const Array<int>& vertexIndices = faceVertexIndices[f];
            if (blend) {
                const Array<int>& blendIndices = faceBlendIndices[f];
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
    if (opaqueIndexBuffer->offset == 0 && GlTile::blendIndexBuffer->offset == 0) {
        return;
    }
    if ((texture == -1) || depthOnly) {
        GlRenderer::setTextureId(-1);
        MaterialManager::setMaterial(0, 0);
    } else {
        Rasteriser::textureProvider->bindTexture(texture);
    }
    const int stride = underwater ? 40 : 36;
    vertexBuffer->bindArray();
    glVertexPointer(3, GL_FLOAT, stride, vertexBuffer->at(0));
    glColorPointer(4, GL_UNSIGNED_BYTE, stride, vertexBuffer->at(12));
    if (Preferences::highDetailLighting) {
        glNormalPointer(GL_FLOAT, stride, vertexBuffer->at(16));
    }
    glTexCoordPointer(2, GL_FLOAT, stride, vertexBuffer->at(28));
    if (underwater) {
        glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
        glTexCoordPointer(1, GL_FLOAT, stride, vertexBuffer->at(36));
        glClientActiveTexture(GL_TEXTURE0);
    }
    if (GlRenderer::arbVboSupported) {
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }
    if (opaqueIndexBuffer->offset != 0) {
        GlRenderer::setDepthLayer(depthLayer);
        glDrawElements(GL_TRIANGLES, opaqueIndexBuffer->offset / 4, GL_UNSIGNED_INT, opaqueIndexBuffer->data.data());
    }
    if (blendIndexBuffer->offset != 0) {
        GlRenderer::setDepthLayer(depthLayer - 100.0f);
        GlRenderer::disableDepthMask();
        glDrawElements(GL_TRIANGLES, blendIndexBuffer->offset / 4, GL_UNSIGNED_INT, blendIndexBuffer->data.data());
        GlRenderer::enableDepthMask();
    }
}

int GlTile::addFace(int plane, int tileX, int tileY, Array<int> vertexIndices, Array<int> blendIndices, bool isBlend) {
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
