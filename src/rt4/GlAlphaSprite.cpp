#include "rt4/GlAlphaSprite.h"

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IntUtils.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// (GlSprite's constructor uploads through this class's uploadPixels in Java: see GlSprite::Deferred)
GlAlphaSprite::GlAlphaSprite(int width, int height, int offsetX, int offsetY, int innerWidth, int innerHeight, jvm::JArray<int> pixels)
    : GlSprite(Deferred(), width, height, offsetX, offsetY, innerWidth, innerHeight, pixels) {
    upload();
}

GlAlphaSprite::GlAlphaSprite(jvm::Ref<SoftwareSprite> sprite) : GlSprite(Deferred(), sprite) {
    upload();
}

GlAlphaSprite::~GlAlphaSprite() {
}

void GlAlphaSprite::uploadPixels(jvm::JArray<int> pixels) {
    powerOfTwoWidth = IntUtils::clp2(width);
    powerOfTwoHeight = IntUtils::clp2(height);
    jvm::JArray<int8_t> rgba = jvm::JArray<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
    int destIdx = 0;
    int srcIdx = 0;
    int rowPad = (powerOfTwoWidth - width) * 4;
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int pixel = pixels[srcIdx++];
            if (pixel == 0) {
                destIdx += 4;
            } else {
                rgba[destIdx++] = (int8_t)(pixel >> 16);
                rgba[destIdx++] = (int8_t)(pixel >> 8);
                rgba[destIdx++] = (int8_t)pixel;
                rgba[destIdx++] = (int8_t)(pixel >> 24);
            }
        }
        destIdx += rowPad;
    }
    jvm::Ref<jext::java_nio_ByteBuffer> buf = jext::java_nio_ByteBuffer::wrap(rgba);
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (textureId == -1) {
        jvm::JArray<int> texId = jvm::JArray<int>(1);
        gl->glGenTextures(1, texId, 0);
        textureId = texId[0];
    }
    GlRenderer::setTextureId(textureId);
    gl->glTexImage2D(3553, 0, 6408, powerOfTwoWidth, powerOfTwoHeight, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(buf));
    GlCleaner::onCard2d += buf->limit() - textureDataSize;
    textureDataSize = buf->limit();
}

} // namespace rt4
