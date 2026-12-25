#include "rt4/GlTexture.h"

#include "rt4/Buffer.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/Js5.h"
#include "rt4/MaterialManager.h"
#include "rt4/SecondaryNode.h"
#include "rt4/Texture.h"
#include "rt4/TextureDetail.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> GlTexture::scrollBuffer;

GlTexture::GlTexture(jvm::Ref<Buffer> buf) {
    texture = jvm::jnew<Texture>(buf);
    blurred = buf->g1() == 1;
    mirrored = buf->g1() == 1;
    wrapS = buf->g1() == 1;
    wrapT = buf->g1() == 1;
    int blendMode = buf->g1() & 0x3;
    scrollSpeedU = (int)buf->g1b();
    scrollSpeedV = (int)buf->g1b();
    int mipmap = buf->g1();
    buf->g1();
    if (blendMode == 1) {
        combineRgbMode = 2;
    } else if (blendMode == 2) {
        combineRgbMode = 3;
    } else if (blendMode == 3) {
        combineRgbMode = 4;
    } else {
        combineRgbMode = 0;
    }
    mipmapMode = (mipmap >> 4) & 0xF;
}

GlTexture::~GlTexture() {
    GlTexture::finalize();   // Java ran finalize() when the object became unreachable
}

jvm::JArray<int> GlTexture::getAnimatedPixels(jvm::Ref<TextureProvider> provider, float progress, jvm::Ref<Js5> archive, bool lowDetail) {
    if ((animatedPixels == nullptr) || (animationProgress != progress)) {
        if (!texture->isReady(provider, archive)) {
            return nullptr;
        }
        int size = lowDetail ? 64 : 128;
        animatedPixels = texture->generateArgbPixels(size, mirrored, size, (double)progress, archive, provider, true);
        animationProgress = progress;
        if (blurred) {
            jvm::JArray<int> redSums = jvm::JArray<int>(size);
            jvm::JArray<int> blurredPixels = jvm::JArray<int>(size * size);
            jvm::JArray<int> greenSums = jvm::JArray<int>(size);
            jvm::JArray<int> blueSums = jvm::JArray<int>(size);
            int leadPos = 0;
            int trailPos = leadPos = size;
            int totalPixels = size * size;
            int lastCol = size - 1;
            int lastRow = size - 1;
            int col = 0;
            int i = 0;
            for (i = 2; i >= 0; i--) {
                for (col = lastRow; col >= 0; col--) {
                    leadPos--;
                    int pixel = animatedPixels[leadPos];
                    redSums[col] += (pixel >> 16) & 0xFF;
                    greenSums[col] += (pixel >> 8) & 0xFF;
                    blueSums[col] += pixel & 0xFF;
                }
                if (leadPos == 0) {
                    leadPos = totalPixels;
                }
            }
            int destPos = totalPixels;
            for (int row = lastCol; row >= 0; row--) {
                int greenAcc = 0;
                int blueAcc = 0;
                int redAcc = 0;
                int trailCol = 1;
                int leadCol = 1;
                for (col = 2; col >= 0; col--) {
                    leadCol--;
                    greenAcc += greenSums[leadCol];
                    blueAcc += blueSums[leadCol];
                    redAcc += redSums[leadCol];
                    if (leadCol == 0) {
                        leadCol = size;
                    }
                }
                for (col = lastRow; col >= 0; col--) {
                    trailCol--;
                    int g = greenAcc / 9;
                    int b = blueAcc / 9;
                    leadCol--;
                    i = redAcc / 9;
                    destPos--;
                    blurredPixels[destPos] = b | (i << 16) | (g << 8);
                    redAcc += redSums[leadCol] - redSums[trailCol];
                    blueAcc += blueSums[leadCol] - blueSums[trailCol];
                    greenAcc += greenSums[leadCol] - greenSums[trailCol];
                    if (trailCol == 0) {
                        trailCol = size;
                    }
                    if (leadCol == 0) {
                        leadCol = size;
                    }
                }
                for (col = lastRow; col >= 0; col--) {
                    trailPos--;
                    int removedPixel = animatedPixels[trailPos];
                    leadPos--;
                    int addedPixel = animatedPixels[leadPos];
                    redSums[col] += ((addedPixel >> 16) & 0xFF) - ((removedPixel >> 16) & 0xFF);
                    greenSums[col] += ((addedPixel >> 8) & 0xFF) - ((removedPixel >> 8) & 0xFF);
                    blueSums[col] += (addedPixel & 0xFF) - (removedPixel & 0xFF);
                }
                if (trailPos == 0) {
                    trailPos = totalPixels;
                }
                if (leadPos == 0) {
                    leadPos = totalPixels;
                }
            }
            animatedPixels = blurredPixels;
        }
    }
    return animatedPixels;
}

bool GlTexture::bind(jvm::Ref<Js5> archive, jvm::Ref<TextureProvider> provider, bool lowDetail) {
    if (!texture->isReady(provider, archive)) {
        return false;
    }
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    int size = lowDetail ? 64 : 128;
    int flags = MaterialManager::getFlags();
    if ((flags & 0x1) == 0) {
        if (textureId != -1 && TextureDetail::finished(*this)) {  // not in Java
            GlCleaner::deleteTexture(textureId, textureSize, contextId);
            textureSize = 0;
            textureId = -1;
        }
        if (textureId == -1) {
            jvm::JArray<int> temp = jvm::JArray<int>(1);
            gl->glGenTextures(1, temp, 0);
            contextId = GlCleaner::contextId;
            textureId = temp[0];
            GlRenderer::setTextureId(textureId);
            // Not in Java: the texture detail setting, which makes the image larger
            jvm::JArray<int8_t> rgba;
            int scale = mipmapMode == 2 ? TextureDetail::create(*this, size, provider, archive, rgba) : 1;
            if (scale == 1 && rgba == nullptr) {
                rgba = texture->generateRgbaBytes(size, size, mirrored, provider, 0.7, archive);
            }
            jvm::Ref<jext::java_nio_ByteBuffer> pixels = scale == 1 ? jext::java_nio_ByteBuffer::wrap(rgba) : nullptr;
            if (mipmapMode == 2) {
                int num_mipmaps = 4;
                if (scale == 1) {
                    gl->glTexStorage2D(3553, num_mipmaps, 32856, size, size);
                    gl->glTexSubImage2D(3553, 0, 0, 0, size, size, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(pixels));
                    gl->glGenerateMipmap(3553);
                }
                gl->glTexParameteri(3553, 10242, 10497);
                gl->glTexParameteri(3553, 10243, 10497);
                gl->glTexParameteri(3553, 10240, 9729);
                gl->glTexParameteri(3553, 10241, 9987);
                int bytes = size * size * 4 * scale * scale;
                GlCleaner::onCardTexture += bytes * 4 / 3 - textureSize;
                textureSize = bytes * 4 / 3;
            } else if (mipmapMode == 1) {
                int level = 0;
                while (true) {
                    gl->glTexImage2D(3553, level++, 6408, size, size, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(pixels));
                    size >>= 1;
                    if (size == 0) {
                        gl->glTexParameteri(3553, 10241, 9987);
                        gl->glTexParameteri(3553, 10240, 9729);
                        GlCleaner::onCardTexture += pixels->limit() * 4 / 3 - textureSize;
                        textureSize = pixels->limit() * 4 / 3;
                        break;
                    }
                    pixels = jext::java_nio_ByteBuffer::wrap(texture->generateRgbaBytes(size, size, mirrored, provider, 0.7, archive));
                }
            } else {
                gl->glTexImage2D(3553, 0, 6408, size, size, 0, 6408, 5121, jvm::Ref<jext::java_nio_Buffer>(pixels));
                gl->glTexParameteri(3553, 10241, 9729);
                gl->glTexParameteri(3553, 10240, 9729);
                GlCleaner::onCardTexture += pixels->limit() - textureSize;
                textureSize = pixels->limit();
            }
            gl->glTexParameteri(3553, 10242, wrapS ? 10497 : 33071);
            gl->glTexParameteri(3553, 10243, wrapT ? 10497 : 33071);
        } else {
            GlRenderer::setTextureId(textureId);
        }
    }
    if ((flags & 0x2) == 0) {
        GlRenderer::setTextureCombineRgbMode(combineRgbMode);
    }
    if ((flags & 0x4) == 0) {
        GlRenderer::setTextureCombineAlphaMode(0);
    }
    if ((flags & 0x8) == 0) {
        if (scrollSpeedV == 0 && scrollSpeedU == 0) {
            GlRenderer::resetTextureMatrix();
        } else {
            float scrollV = (float)(scrollSpeedV * GlRenderer::animationClock) / (float)size;
            float scrollU = (float)(scrollSpeedU * GlRenderer::animationClock) / (float)size;
            GlRenderer::translateTextureMatrix(scrollU, scrollV, 0.0f);
        }
    }
    return true;
}

jvm::JArray<int> GlTexture::getPixels(bool lowDetail, jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive) {
    if (texture->isReady(provider, archive)) {
        int size = lowDetail ? 64 : 128;
        return texture->generateArgbPixels(size, mirrored, size, 1.0, archive, provider, false);
    } else {
        return nullptr;
    }
}

bool GlTexture::isReady(jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive) {
    return texture->isReady(provider, archive);
}

void GlTexture::scrollAnimation(int clock_) {
    if ((animatedPixels == nullptr) || (scrollSpeedV == 0 && scrollSpeedU == 0)) {
        return;
    }
    if ((scrollBuffer == nullptr) || (scrollBuffer.length() < animatedPixels.length())) {
        scrollBuffer = jvm::JArray<int>(animatedPixels.length());
    }
    int scrollU = clock_ * scrollSpeedU;
    int size = animatedPixels.length() == 4096 ? 64 : 128;
    int totalPixels = animatedPixels.length();
    int sizeMask = size - 1;
    int scrollVOffset = scrollSpeedV * clock_ * size;
    int totalMask = totalPixels - 1;
    for (int rowStart = 0; rowStart < totalPixels; rowStart += size) {
        int srcRow = (scrollVOffset + rowStart) & totalMask;
        for (int col = 0; col < size; col++) {
            int srcIdx = (sizeMask & (col + scrollU)) + srcRow;
            int destIdx = col + rowStart;
            scrollBuffer[destIdx] = animatedPixels[srcIdx];
        }
    }
    jvm::JArray<int> temp = animatedPixels;
    animatedPixels = scrollBuffer;
    scrollBuffer = temp;
}

void GlTexture::finalize() {
    if (textureId != -1) {
        GlCleaner::deleteTexture(textureId, textureSize, contextId);
        textureSize = 0;
        textureId = -1;
    }
    (void)0;
}

} // namespace rt4
