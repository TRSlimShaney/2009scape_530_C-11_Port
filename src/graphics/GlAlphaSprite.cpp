#include "graphics/GlAlphaSprite.h"

#include "core/IntUtils.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/SoftwareSprite.h"
#include "platform/OpenGL.h"

namespace rt4 {

// (GlSprite's constructor uploads through this class's uploadPixels in Java: see GlSprite::Deferred)
GlAlphaSprite::GlAlphaSprite(int width, int height, int offsetX, int offsetY, int innerWidth, int innerHeight, Array<int> pixels)
    : GlSprite(Deferred(), width, height, offsetX, offsetY, innerWidth, innerHeight, pixels) {
    upload();
}

GlAlphaSprite::GlAlphaSprite(Ref<SoftwareSprite> sprite) : GlSprite(Deferred(), sprite) {
    upload();
}

void GlAlphaSprite::uploadPixels(Array<int> pixels) {
    powerOfTwoWidth = ints::roundUpToPowerOf2(width);
    powerOfTwoHeight = ints::roundUpToPowerOf2(height);
    Array<int8_t> rgba = Array<int8_t>(powerOfTwoWidth * powerOfTwoHeight * 4);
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
    if (textureId == -1) {
        textureId = platform::OpenGl::newTexture();
    }
    GlRenderer::setTextureId(textureId);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, powerOfTwoWidth, powerOfTwoHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba.data());
    GlCleaner::onCard2d += rgba.length() - textureDataSize;
    textureDataSize = rgba.length();
}

} // namespace rt4
