// rt4/GlTexture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/GlTexture.h"

#include "rt4/Buffer.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/Js5.h"
#include "rt4/MaterialManager.h"
#include "rt4/SecondaryNode.h"
#include "rt4/Texture.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GlTexture -------------------------------------------------------------

jvm::JArray<jint> GlTexture::scrollBuffer;

// client!uh.<init> (Lclient!wa;)V
GlTexture::GlTexture(jvm::Ref<Buffer> buf) {
    this->texture = jvm::jnew<Texture>(buf);
    this->blurred = buf->g1() == 1;
    this->mirrored = buf->g1() == 1;
    this->wrapS = buf->g1() == 1;
    this->wrapT = buf->g1() == 1;
    jint blendMode = buf->g1() & 0x3;
    this->scrollSpeedU = (jint)buf->g1b();
    this->scrollSpeedV = (jint)buf->g1b();
    jint mipmap = buf->g1();
    buf->g1();
    if (blendMode == 1) {
        this->combineRgbMode = 2;
    } else if (blendMode == 2) {
        this->combineRgbMode = 3;
    } else if (blendMode == 3) {
        this->combineRgbMode = 4;
    } else {
        this->combineRgbMode = 0;
    }
    this->mipmapMode = (mipmap >> 4) & 0xF;
}

GlTexture::~GlTexture() {
}

// client!uh.a (Lclient!m;IFLclient!ve;Z)[I
jvm::JArray<jint> GlTexture::getAnimatedPixels(jvm::Ref<TextureProvider> provider, jfloat progress, jvm::Ref<Js5> archive, jboolean lowDetail) {
    if ((this->animatedPixels == nullptr) || (this->animationProgress != progress)) {
        if (!this->texture->isReady(provider, archive)) {
            return nullptr;
        }
        jint size = lowDetail ? 64 : 128;
        this->animatedPixels = this->texture->generateArgbPixels(size, this->mirrored, size, (jdouble)progress, archive, provider, true);
        this->animationProgress = progress;
        if (this->blurred) {
            jvm::JArray<jint> redSums = jvm::JArray<jint>(size);
            jvm::JArray<jint> blurredPixels = jvm::JArray<jint>(size * size);
            jvm::JArray<jint> greenSums = jvm::JArray<jint>(size);
            jvm::JArray<jint> blueSums = jvm::JArray<jint>(size);
            jint leadPos = 0;
            jint trailPos = leadPos = size;
            jint totalPixels = size * size;
            jint lastCol = size - 1;
            jint lastRow = size - 1;
            jint col = 0;
            jint i = 0;
            for (i = 2; i >= 0; i--) {
                for (col = lastRow; col >= 0; col--) {
                    leadPos--;
                    jint pixel = this->animatedPixels[leadPos];
                    redSums[col] += (pixel >> 16) & 0xFF;
                    greenSums[col] += (pixel >> 8) & 0xFF;
                    blueSums[col] += pixel & 0xFF;
                }
                if (leadPos == 0) {
                    leadPos = totalPixels;
                }
            }
            jint destPos = totalPixels;
            for (jint row = lastCol; row >= 0; row--) {
                jint greenAcc = 0;
                jint blueAcc = 0;
                jint redAcc = 0;
                jint trailCol = 1;
                jint leadCol = 1;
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
                    jint g = greenAcc / 9;
                    jint b = blueAcc / 9;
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
                    jint removedPixel = this->animatedPixels[trailPos];
                    leadPos--;
                    jint addedPixel = this->animatedPixels[leadPos];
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
            this->animatedPixels = blurredPixels;
        }
    }
    return this->animatedPixels;
}

// client!uh.a (Lclient!ve;Lclient!m;IZ)Z
jboolean GlTexture::bind(jvm::Ref<Js5> archive, jvm::Ref<TextureProvider> provider, jboolean lowDetail) {
    RT4_NOT_PORTED("GlTexture.bind(Js5, TextureProvider, boolean)");
    /* Java:
    {
            if (!this.texture.isReady(provider, archive)) {
                return false;
            }
            GL2 gl = GlRenderer.gl;
            int size = lowDetail ? 64 : 128;
            int flags = MaterialManager.getFlags();
            if ((flags & 0x1) == 0) {
                if (this.textureId == -1) {
                    int[] temp = new int[1];
                    gl.glGenTextures(1, temp, 0);
                    this.contextId = GlCleaner.contextId;
                    this.textureId = temp[0];
                    GlRenderer.setTextureId(this.textureId);
                    ByteBuffer pixels = ByteBuffer.wrap(this.texture.generateRgbaBytes(size, size, this.mirrored, provider, 0.7D, archive));
                    if (this.mipmapMode == 2) {
                        // Old GLU code:
    //                     GLUgl2es1 local201 = new GLUgl2es1();
    //                     local201.gluBuild2DMipmaps(3553, 6408, size, size, 6408, 5121, pixels);
    //                     gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR_MIPMAP_LINEAR);
    //                     gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);

                        // New code (OpenGL 4+?) w/ texStorage
                        int num_mipmaps = 4;
                        gl.glTexStorage2D(GL2.GL_TEXTURE_2D, num_mipmaps, GL2.GL_RGBA8, size, size);
                        gl.glTexSubImage2D(GL2.GL_TEXTURE_2D, 0, 0, 0, size, size, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, pixels);
                        gl.glGenerateMipmap(GL2.GL_TEXTURE_2D);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_REPEAT);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, GL2.GL_REPEAT);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR_MIPMAP_LINEAR);

                        // New code (OpenGL 3.0+) w/o texStorage
    //                    gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA8, size, size, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, pixels);
    //                    gl.glGenerateMipmap(GL2.GL_TEXTURE_2D);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_REPEAT);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, GL2.GL_REPEAT);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR_MIPMAP_LINEAR);

                        // New code (OpenGL 1.4):
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_REPEAT);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, GL2.GL_REPEAT);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR_MIPMAP_LINEAR);
    //                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_GENERATE_MIPMAP, GL2.GL_TRUE);
    //                    gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA8, size, size, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, pixels);

                        GlCleaner.onCardTexture += pixels.limit() * 4 / 3 - this.textureSize;
                        this.textureSize = pixels.limit() * 4 / 3;
                    } else if (this.mipmapMode == 1) {
                        int level = 0;
                        while (true) {
                            gl.glTexImage2D(GL2.GL_TEXTURE_2D, level++, GL2.GL_RGBA, size, size, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, pixels);
                            size >>= 0x1;
                            if (size == 0) {
                                gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR_MIPMAP_LINEAR);
                                gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
                                GlCleaner.onCardTexture += pixels.limit() * 4 / 3 - this.textureSize;
                                this.textureSize = pixels.limit() * 4 / 3;
                                break;
                            }
                            pixels = ByteBuffer.wrap(this.texture.generateRgbaBytes(size, size, this.mirrored, provider, 0.7D, archive));
                        }
                    } else {
                        gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_RGBA, size, size, 0, GL2.GL_RGBA, GL2.GL_UNSIGNED_BYTE, pixels);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
                        gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
                        GlCleaner.onCardTexture += pixels.limit() - this.textureSize;
                        this.textureSize = pixels.limit();
                    }
                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_S, this.wrapS ? GL2.GL_REPEAT : GL2.GL_CLAMP_TO_EDGE);
                    gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_WRAP_T, this.wrapT ? GL2.GL_REPEAT : GL2.GL_CLAMP_TO_EDGE);
                } else {
                    GlRenderer.setTextureId(this.textureId);
                }
            }
            if ((flags & 0x2) == 0) {
                GlRenderer.setTextureCombineRgbMode(this.combineRgbMode);
            }
            if ((flags & 0x4) == 0) {
                GlRenderer.setTextureCombineAlphaMode(0);
            }
            if ((flags & 0x8) == 0) {
                if (this.scrollSpeedV == 0 && this.scrollSpeedU == 0) {
                    GlRenderer.resetTextureMatrix();
                } else {
                    float scrollV = (float) (this.scrollSpeedV * GlRenderer.animationClock) / (float) size;
                    float scrollU = (float) (this.scrollSpeedU * GlRenderer.animationClock) / (float) size;
                    GlRenderer.translateTextureMatrix(scrollU, scrollV, 0.0F);
                }
            }
            return true;
        }
    */
}

// client!uh.a (ZZLclient!m;Lclient!ve;)[I
jvm::JArray<jint> GlTexture::getPixels(jboolean lowDetail, jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive) {
    if (this->texture->isReady(provider, archive)) {
        jint size = lowDetail ? 64 : 128;
        return this->texture->generateArgbPixels(size, this->mirrored, size, 1.0, archive, provider, false);
    } else {
        return nullptr;
    }
}

// client!uh.a (ILclient!m;Lclient!ve;)Z
jboolean GlTexture::isReady(jvm::Ref<TextureProvider> provider, jvm::Ref<Js5> archive) {
    return this->texture->isReady(provider, archive);
}

// client!uh.a (IB)V
void GlTexture::scrollAnimation(jint clock_) {
    if ((this->animatedPixels == nullptr) || (this->scrollSpeedV == 0 && this->scrollSpeedU == 0)) {
        return;
    }
    if ((GlTexture::scrollBuffer == nullptr) || (GlTexture::scrollBuffer.length() < this->animatedPixels.length())) {
        GlTexture::scrollBuffer = jvm::JArray<jint>(this->animatedPixels.length());
    }
    jint scrollU = clock_ * this->scrollSpeedU;
    jint size = this->animatedPixels.length() == 4096 ? 64 : 128;
    jint totalPixels = this->animatedPixels.length();
    jint sizeMask = size - 1;
    jint scrollVOffset = this->scrollSpeedV * clock_ * size;
    jint totalMask = totalPixels - 1;
    for (jint rowStart = 0; rowStart < totalPixels; rowStart += size) {
        jint srcRow = (scrollVOffset + rowStart) & totalMask;
        for (jint col = 0; col < size; col++) {
            jint srcIdx = (sizeMask & (col + scrollU)) + srcRow;
            jint destIdx = col + rowStart;
            GlTexture::scrollBuffer[destIdx] = this->animatedPixels[srcIdx];
        }
    }
    jvm::JArray<jint> temp = this->animatedPixels;
    this->animatedPixels = GlTexture::scrollBuffer;
    GlTexture::scrollBuffer = temp;
}

// client!uh.finalize ()V
void GlTexture::finalize() {
    RT4_NOT_PORTED("GlTexture.finalize()");
    /* Java:
    {
        if (this.textureId != -1) {
            GlCleaner.deleteTexture(this.textureId, this.textureSize, this.contextId);
            this.textureSize = 0;
            this.textureId = -1;
        }
        super.finalize();
    }
    */
}


} // namespace rt4
