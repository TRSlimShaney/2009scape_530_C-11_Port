#include "rt4/SpecularMaterialRenderer.h"

#include <cmath>

#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Preferences.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

SpecularMaterialRenderer::SpecularMaterialRenderer() {
    if (GlRenderer::arbTextureCubeMapSupported && GlRenderer::maxTextureUnits >= 2) {
        createCubeMapTextures();
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glBindTexture(34067, cubeMapTextureIds[0]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        gl->glBindTexture(34067, cubeMapTextureIds[1]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        gl->glBindTexture(34067, cubeMapTextureIds[2]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        limitedTextureUnits = GlRenderer::maxTextureUnits < 3;
    }
    initDisplayLists();
}

SpecularMaterialRenderer::~SpecularMaterialRenderer() {
}

void SpecularMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    displayListBase = gl->glGenLists(2);
    gl->glNewList(displayListBase, 4864);
    if (cubeMapTextureIds == nullptr) {
        gl->glTexEnvi(8960, 34184, 34167);
    } else {
        gl->glActiveTexture(33985);
        gl->glTexGeni(8192, 9472, 34065);
        gl->glTexGeni(8193, 9472, 34065);
        gl->glTexGeni(8194, 9472, 34065);
        gl->glEnable(3168);
        gl->glEnable(3169);
        gl->glEnable(3170);
        gl->glEnable(34067);
        gl->glMatrixMode(5890);
        gl->glLoadIdentity();
        gl->glRotatef(22.5f, 1.0f, 0.0f, 0.0f);
        gl->glMatrixMode(5888);
        if (limitedTextureUnits) {
            gl->glTexEnvi(8960, 34161, 260);
            gl->glTexEnvi(8960, 34192, 770);
            gl->glTexEnvi(8960, 34162, 7681);
            gl->glTexEnvi(8960, 34184, 34167);
        } else {
            gl->glTexEnvi(8960, 34161, 7681);
            gl->glTexEnvi(8960, 34176, 34168);
            gl->glTexEnvi(8960, 34162, 8448);
            gl->glActiveTexture(33986);
            gl->glTexEnvi(8960, 8704, 34160);
            gl->glTexEnvi(8960, 34161, 260);
            gl->glTexEnvi(8960, 34176, 34168);
            gl->glTexEnvi(8960, 34177, 34168);
            gl->glTexEnvi(8960, 34193, 770);
            gl->glTexEnvi(8960, 34162, 7681);
            gl->glTexEnvi(8960, 34184, 34167);
            gl->glBindTexture(3553, GlRenderer::defaultTextureId);
            gl->glEnable(3553);
        }
        gl->glActiveTexture(33984);
    }
    gl->glEndList();
    gl->glNewList(displayListBase + 1, 4864);
    if (cubeMapTextureIds == nullptr) {
        gl->glTexEnvi(8960, 34184, 5890);
    } else {
        gl->glActiveTexture(33985);
        gl->glDisable(3168);
        gl->glDisable(3169);
        gl->glDisable(3170);
        gl->glDisable(34067);
        gl->glMatrixMode(5890);
        gl->glLoadIdentity();
        gl->glMatrixMode(5888);
        if (limitedTextureUnits) {
            gl->glTexEnvi(8960, 34161, 8448);
            gl->glTexEnvi(8960, 34192, 768);
            gl->glTexEnvi(8960, 34162, 8448);
            gl->glTexEnvi(8960, 34184, 5890);
        } else {
            gl->glTexEnvi(8960, 34161, 8448);
            gl->glTexEnvi(8960, 34176, 5890);
            gl->glActiveTexture(33986);
            gl->glTexEnvi(8960, 8704, 8448);
            gl->glTexEnvi(8960, 34161, 8448);
            gl->glTexEnvi(8960, 34176, 5890);
            gl->glTexEnvi(8960, 34193, 768);
            gl->glTexEnvi(8960, 34162, 8448);
            gl->glTexEnvi(8960, 34184, 5890);
            gl->glDisable(3553);
        }
        gl->glActiveTexture(33984);
    }
    gl->glEndList();
}

void SpecularMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (Preferences::highDetailLighting) {
        gl->glCallList(displayListBase + 1);
    } else {
        gl->glTexEnvi(8960, 34184, 5890);
    }
}

int SpecularMaterialRenderer::getFlags() {
    return 4;
}

void SpecularMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureCombineAlphaMode(1);
    if (Preferences::highDetailLighting) {
        gl->glCallList(displayListBase);
    } else {
        gl->glTexEnvi(8960, 34184, 34167);
    }
}

void SpecularMaterialRenderer::setArgument(int level) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (Preferences::highDetailLighting && cubeMapTextureIds != nullptr) {
        gl->glActiveTexture(33985);
        gl->glBindTexture(34067, cubeMapTextureIds[level - 1]);
        gl->glActiveTexture(33984);
    }
}

void SpecularMaterialRenderer::createCubeMapTextures() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (cubeMapTextureIds == nullptr) {
        cubeMapTextureIds = jvm::JArray<int>(3);
        gl->glGenTextures(3, cubeMapTextureIds, 0);
    }
    jvm::JArray<int8_t> lowSpecular = jvm::JArray<int8_t>(4096);
    jvm::JArray<int8_t> highSpecular = jvm::JArray<int8_t>(4096);
    jvm::JArray<int8_t> medSpecular = jvm::JArray<int8_t>(4096);
    for (int face = 0; face < 6; face++) {
        int pixelIdx = 0;
        for (int row = 0; row < 64; row++) {
            for (int col = 0; col < 64; col++) {
                float u = (float)col * 2.0f / 64.0f - 1.0f;
                float v = (float)row * 2.0f / 64.0f - 1.0f;
                float invLen = (float)(1.0 / std::sqrt((double)(u * u + v * v + 1.0f)));
                float normalU = u * invLen;
                float normalV = v * invLen;
                float specular = 0;
                if (face == 0) {
                    specular = -normalU;
                } else if (face == 1) {
                    specular = normalU;
                } else if (face == 2) {
                    specular = normalV;
                } else if (face == 3) {
                    specular = -normalV;
                } else if (face == 4) {
                    specular = invLen;
                } else {
                    specular = -invLen;
                }
                int highVal = 0;
                int medVal = 0;
                int lowVal = 0;
                if (specular > 0.0f) {
                    highVal = jvm::d2i((std::pow((double)specular, 96.0) * 255.0));
                    medVal = jvm::d2i((std::pow((double)specular, 36.0) * 255.0));
                    lowVal = jvm::d2i((std::pow((double)specular, 12.0) * 255.0));
                } else {
                    lowVal = 0;
                    medVal = 0;
                    highVal = 0;
                }
                if (GlRenderer::maxTextureUnits < 3) {
                    highVal /= 5;
                    medVal /= 5;
                    lowVal /= 5;
                } else {
                    highVal /= 2;
                    medVal /= 2;
                    lowVal /= 2;
                }
                highSpecular[pixelIdx] = (int8_t)highVal;
                medSpecular[pixelIdx] = (int8_t)medVal;
                lowSpecular[pixelIdx] = (int8_t)lowVal;
                pixelIdx++;
            }
        }
        gl->glBindTexture(34067, cubeMapTextureIds[0]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(highSpecular)));
        gl->glBindTexture(34067, cubeMapTextureIds[1]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(medSpecular)));
        gl->glBindTexture(34067, cubeMapTextureIds[2]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(lowSpecular)));
        GlCleaner::onCardTexture += 12288;
    }
}

} // namespace rt4
