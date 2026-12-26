#include "graphics/GlSolidColorTexture.h"

#include "core/SecondaryNode.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "platform/OpenGL.h"

namespace rt4 {

GlSolidColorTexture::GlSolidColorTexture(int hsl) {
    textureId = platform::OpenGl::newTexture();
    contextId = GlCleaner::contextId;
    GlRenderer::setTextureId(textureId);
    int rgb = Rasteriser::palette[hsl];
    const uint8_t rgba[4] = {(uint8_t)(rgb >> 16), (uint8_t)(rgb >> 8), (uint8_t)rgb, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    GlCleaner::onCardTexture += (int)sizeof rgba - textureSize;
    textureSize = (int)sizeof rgba;
}

GlSolidColorTexture::~GlSolidColorTexture() {
    GlSolidColorTexture::finalize();   // Java ran finalize() when the object became unreachable
}

void GlSolidColorTexture::finalize() {
    if (textureId != -1) {
        GlCleaner::deleteTexture(textureId, textureSize, contextId);
        textureId = -1;
        textureSize = 0;
    }
}

void GlSolidColorTexture::bind() {
    int flags = MaterialManager::getFlags();
    if ((flags & 0x1) == 0) {
        GlRenderer::setTextureId(textureId);
    }
    if ((flags & 0x2) == 0) {
        GlRenderer::setTextureCombineRgbMode(0);
    }
    if ((flags & 0x4) == 0) {
        GlRenderer::setTextureCombineAlphaMode(0);
    }
}

} // namespace rt4
