#include "world/Shadow.h"

#include "core/Buffer.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlBuffer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

Array<int8_t> Shadow::pixels = Array<int8_t>(16384);

Shadow::Shadow() {
    textureId = platform::OpenGl::newTexture();
    GlCleaner::onCardTexture += 16384;
    GlRenderer::setTextureId(textureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

Shadow::~Shadow() = default;

void Shadow::buildShadowMesh(Array<Array<int>> heightmap, int tileX, int tileY) {
    Ref<Buffer> vtxBuf = makeRef<Buffer>(1620);
    int x = 0;
    for (int y = 0; y <= 8; y++) {
        for (x = 0; x <= 8; x++) {
            vtxBuf->ipFloat((float)x / 8.0f);
            vtxBuf->ipFloat((float)y / 8.0f);
            vtxBuf->ipFloat((float)(x * 128));
            vtxBuf->ipFloat((float)heightmap[x + tileX][y + tileY]);
            vtxBuf->ipFloat((float)(y * 128));
        }
    }
    vertexBuffer = makeRef<GlBuffer>();
    vertexBuffer->upload(vtxBuf->data, vtxBuf->offset);
    Ref<Buffer> idxBuf = makeRef<Buffer>(1536);
    for (x = 0; x < 8; x++) {
        for (int col = 0; col < 8; col++) {
            idxBuf->ip4(col + (x + 1) * 9);
            idxBuf->ip4(col + x * 9);
            idxBuf->ip4(col + x * 9 + 1);
            idxBuf->ip4(col + (x + 1) * 9);
            idxBuf->ip4(col + x * 9 + 1);
            idxBuf->ip4(col + (x + 1) * 9 + 1);
        }
    }
    indexBuffer = makeRef<GlBuffer>();
    indexBuffer->upload(idxBuf->data, idxBuf->offset);
}

bool Shadow::updateShadowTexture(Ref<SoftwareIndexedSprite> sprite, int offsetX, int offsetY) {
    Array<int8_t> src = sprite->pixels;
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
    GlRenderer::setTextureId(textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, 128, 128, 0, GL_ALPHA, GL_UNSIGNED_BYTE, pixels.data());
    return true;
}

void Shadow::renderShadow() {
    GlRenderer::setTextureId(textureId);
    vertexBuffer->bindArray();
    glInterleavedArrays(GL_T2F_V3F, 20, vertexBuffer->at(0));
    GlRenderer::normalArrayEnabled = false;
    indexBuffer->bindElementArray();
    glDrawElements(GL_TRIANGLES, 384, GL_UNSIGNED_INT, indexBuffer->at(0));
}

} // namespace rt4
