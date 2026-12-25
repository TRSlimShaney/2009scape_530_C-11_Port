#include "graphics/GlSolidColorTexture.h"

#include "core/SecondaryNode.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/Rasteriser.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

GlSolidColorTexture::GlSolidColorTexture(int hsl) {
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    JArray<int> temp = JArray<int>(1);
    gl->glGenTextures(1, temp, 0);
    textureId = temp[0];
    contextId = GlCleaner::contextId;
    GlRenderer::setTextureId(textureId);
    int rgb = Rasteriser::palette[hsl];
    JArray<int8_t> bytes = JArray<int8_t>{(int8_t)(rgb >> 16), (int8_t)(rgb >> 8), (int8_t)rgb, (int8_t)-1};
    Ref<jext::java_nio_ByteBuffer> buffer = jext::java_nio_ByteBuffer::wrap(bytes);
    gl->glTexImage2D(3553, 0, 6408, 1, 1, 0, 6408, 5121, Ref<jext::java_nio_Buffer>(buffer));
    gl->glTexParameteri(3553, 10241, 9729);
    gl->glTexParameteri(3553, 10240, 9729);
    GlCleaner::onCardTexture += buffer->limit() - textureSize;
    textureSize = buffer->limit();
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
