// rt4/SpecularMaterialRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SpecularMaterialRenderer ----------------------------------------------

// client!vm.<init> ()V
SpecularMaterialRenderer::SpecularMaterialRenderer() {
    if (GlRenderer::arbTextureCubeMapSupported && GlRenderer::maxTextureUnits >= 2) {
        this->createCubeMapTextures();
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glBindTexture(34067, this->cubeMapTextureIds[0]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        gl->glBindTexture(34067, this->cubeMapTextureIds[1]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        gl->glBindTexture(34067, this->cubeMapTextureIds[2]);
        gl->glTexParameteri(34067, 10241, 9729);
        gl->glTexParameteri(34067, 10240, 9729);
        gl->glTexParameteri(34067, 32882, 33071);
        gl->glTexParameteri(34067, 10242, 33071);
        gl->glTexParameteri(34067, 10243, 33071);
        this->limitedTextureUnits = GlRenderer::maxTextureUnits < 3;
    }
    this->initDisplayLists();
}

SpecularMaterialRenderer::~SpecularMaterialRenderer() {
}

// client!vm.d ()V
void SpecularMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    this->displayListBase = gl->glGenLists(2);
    gl->glNewList(this->displayListBase, 4864);
    if (this->cubeMapTextureIds == nullptr) {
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
        if (this->limitedTextureUnits) {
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
    gl->glNewList(this->displayListBase + 1, 4864);
    if (this->cubeMapTextureIds == nullptr) {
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
        if (this->limitedTextureUnits) {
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

// client!vm.a ()V
void SpecularMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (Preferences::highDetailLighting) {
        gl->glCallList(this->displayListBase + 1);
    } else {
        gl->glTexEnvi(8960, 34184, 5890);
    }
}

// client!vm.c ()I
jint SpecularMaterialRenderer::getFlags() {
    return 4;
}

// client!vm.b ()V
void SpecularMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureCombineAlphaMode(1);
    if (Preferences::highDetailLighting) {
        gl->glCallList(this->displayListBase);
    } else {
        gl->glTexEnvi(8960, 34184, 34167);
    }
}

// client!vm.a (I)V
void SpecularMaterialRenderer::setArgument(jint level) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (Preferences::highDetailLighting && this->cubeMapTextureIds != nullptr) {
        gl->glActiveTexture(33985);
        gl->glBindTexture(34067, this->cubeMapTextureIds[level - 1]);
        gl->glActiveTexture(33984);
    }
}

// client!vm.e ()V
void SpecularMaterialRenderer::createCubeMapTextures() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (this->cubeMapTextureIds == nullptr) {
        this->cubeMapTextureIds = jvm::JArray<jint>(3);
        gl->glGenTextures(3, this->cubeMapTextureIds, 0);
    }
    jvm::JArray<jbyte> lowSpecular = jvm::JArray<jbyte>(4096);
    jvm::JArray<jbyte> highSpecular = jvm::JArray<jbyte>(4096);
    jvm::JArray<jbyte> medSpecular = jvm::JArray<jbyte>(4096);
    for (jint face = 0; face < 6; face++) {
        jint pixelIdx = 0;
        for (jint row = 0; row < 64; row++) {
            for (jint col = 0; col < 64; col++) {
                jfloat u = (jfloat)col * 2.0f / 64.0f - 1.0f;
                jfloat v = (jfloat)row * 2.0f / 64.0f - 1.0f;
                jfloat invLen = (jfloat)(1.0 / std::sqrt((jdouble)(u * u + v * v + 1.0f)));
                jfloat normalU = u * invLen;
                jfloat normalV = v * invLen;
                jfloat specular = 0;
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
                jint highVal = 0;
                jint medVal = 0;
                jint lowVal = 0;
                if (specular > 0.0f) {
                    highVal = jvm::d2i((std::pow((jdouble)specular, 96.0) * 255.0));
                    medVal = jvm::d2i((std::pow((jdouble)specular, 36.0) * 255.0));
                    lowVal = jvm::d2i((std::pow((jdouble)specular, 12.0) * 255.0));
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
                highSpecular[pixelIdx] = (jbyte)highVal;
                medSpecular[pixelIdx] = (jbyte)medVal;
                lowSpecular[pixelIdx] = (jbyte)lowVal;
                pixelIdx++;
            }
        }
        gl->glBindTexture(34067, this->cubeMapTextureIds[0]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(highSpecular)));
        gl->glBindTexture(34067, this->cubeMapTextureIds[1]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(medSpecular)));
        gl->glBindTexture(34067, this->cubeMapTextureIds[2]);
        gl->glTexImage2D(face + 34069, 0, 6406, 64, 64, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(lowSpecular)));
        GlCleaner::onCardTexture += 12288;
    }
}


} // namespace rt4
