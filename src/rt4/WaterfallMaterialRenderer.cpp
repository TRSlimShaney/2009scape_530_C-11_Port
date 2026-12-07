// rt4/WaterfallMaterialRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/WaterfallMaterialRenderer.h"

#include "rt4/GlRenderer.h"
#include "rt4/MaterialManager.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- WaterfallMaterialRenderer ---------------------------------------------

// client!ob.<init> ()V
WaterfallMaterialRenderer::WaterfallMaterialRenderer() {
    this->texGenParams = jvm::JArray<jfloat>(4);  // field initializer
    this->initDisplayLists();
}

WaterfallMaterialRenderer::~WaterfallMaterialRenderer() {
}

// client!ob.c ()I
jint WaterfallMaterialRenderer::getFlags() {
    return 0;
}

// client!ob.a (I)V
void WaterfallMaterialRenderer::setArgument(jint flags) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jfloat animSpeed = (jfloat)(((flags >> 3) & 0x3) + 1) * 0.01f;
    jfloat scrollSpeed = -0.01f * (jfloat)((flags & 0x3) + 1);
    jfloat texScale = (flags & 0x40) == 0 ? 4.8828125E-4f : 9.765625E-4f;
    jboolean horizontal = (flags & 0x80) != 0;
    if (horizontal) {
        this->texGenParams[0] = texScale;
        this->texGenParams[1] = 0.0f;
        this->texGenParams[2] = 0.0f;
        this->texGenParams[3] = 0.0f;
    } else {
        this->texGenParams[2] = texScale;
        this->texGenParams[1] = 0.0f;
        this->texGenParams[3] = 0.0f;
        this->texGenParams[0] = 0.0f;
    }
    gl->glActiveTexture(33985);
    gl->glMatrixMode(5888);
    gl->glPushMatrix();
    gl->glLoadIdentity();
    gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gl->glRotatef((jfloat)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
    gl->glRotatef((jfloat)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
    gl->glTranslatef((jfloat)(-MaterialManager::cameraRenderX), (jfloat)(-MaterialManager::cameraRenderZ), (jfloat)(-MaterialManager::cameraRenderY));
    gl->glTexGenfv(8192, 9474, this->texGenParams, 0);
    this->texGenParams[3] = scrollSpeed * (jfloat)GlRenderer::animationClock;
    this->texGenParams[0] = 0.0f;
    this->texGenParams[2] = 0.0f;
    this->texGenParams[1] = texScale;
    gl->glTexGenfv(8193, 9474, this->texGenParams, 0);
    gl->glPopMatrix();
    if (MaterialManager::allows3DTextureMapping) {
        this->texGenParams[3] = (jfloat)GlRenderer::animationClock * animSpeed;
        this->texGenParams[1] = 0.0f;
        this->texGenParams[0] = 0.0f;
        this->texGenParams[2] = 0.0f;
        gl->glTexGenfv(8194, 9473, this->texGenParams, 0);
    } else {
        jint frameIndex = jvm::f2i(((jfloat)GlRenderer::animationClock * animSpeed * 64.0f));
        gl->glBindTexture(3553, MaterialManager::waterfallTextures[frameIndex % 64]);
    }
    gl->glActiveTexture(33984);
}

// client!ob.a ()V
void WaterfallMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(this->displayListId + 1);
}

// client!ob.b ()V
void WaterfallMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(this->displayListId);
}

// client!ob.b (I)V
void WaterfallMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    this->displayListId = gl->glGenLists(2);
    gl->glNewList(this->displayListId, 4864);
    gl->glActiveTexture(33985);
    if (MaterialManager::allows3DTextureMapping) {
        gl->glBindTexture(32879, MaterialManager::waterfallTextureId);
        gl->glTexGeni(8194, 9472, 9217);
        gl->glEnable(3170);
        gl->glEnable(32879);
    } else {
        gl->glEnable(3553);
    }
    gl->glTexGeni(8192, 9472, 9216);
    gl->glTexGeni(8193, 9472, 9216);
    gl->glEnable(3168);
    gl->glEnable(3169);
    gl->glActiveTexture(33984);
    gl->glEndList();
    gl->glNewList(this->displayListId + 1, 4864);
    gl->glActiveTexture(33985);
    if (MaterialManager::allows3DTextureMapping) {
        gl->glDisable(32879);
        gl->glDisable(3170);
    } else {
        gl->glDisable(3553);
    }
    gl->glDisable(3168);
    gl->glDisable(3169);
    gl->glActiveTexture(33984);
    gl->glEndList();
}


} // namespace rt4
