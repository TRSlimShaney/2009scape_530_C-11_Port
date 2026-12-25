#include "rt4/WaterfallMaterialRenderer.h"

#include "rt4/GlRenderer.h"
#include "rt4/MaterialManager.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

WaterfallMaterialRenderer::WaterfallMaterialRenderer() {
    texGenParams = jvm::JArray<float>(4);
    initDisplayLists();
}

WaterfallMaterialRenderer::~WaterfallMaterialRenderer() {
}

int WaterfallMaterialRenderer::getFlags() {
    return 0;
}

void WaterfallMaterialRenderer::setArgument(int flags) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    float animSpeed = (float)(((flags >> 3) & 0x3) + 1) * 0.01f;
    float scrollSpeed = -0.01f * (float)((flags & 0x3) + 1);
    float texScale = (flags & 0x40) == 0 ? 4.8828125E-4f : 9.765625E-4f;
    bool horizontal = (flags & 0x80) != 0;
    if (horizontal) {
        texGenParams[0] = texScale;
        texGenParams[1] = 0.0f;
        texGenParams[2] = 0.0f;
        texGenParams[3] = 0.0f;
    } else {
        texGenParams[2] = texScale;
        texGenParams[1] = 0.0f;
        texGenParams[3] = 0.0f;
        texGenParams[0] = 0.0f;
    }
    gl->glActiveTexture(33985);
    gl->glMatrixMode(5888);
    gl->glPushMatrix();
    gl->glLoadIdentity();
    gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    gl->glRotatef((float)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
    gl->glRotatef((float)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
    gl->glTranslatef((float)(-MaterialManager::cameraRenderX), (float)(-MaterialManager::cameraRenderZ), (float)(-MaterialManager::cameraRenderY));
    gl->glTexGenfv(8192, 9474, texGenParams, 0);
    texGenParams[3] = scrollSpeed * (float)GlRenderer::animationClock;
    texGenParams[0] = 0.0f;
    texGenParams[2] = 0.0f;
    texGenParams[1] = texScale;
    gl->glTexGenfv(8193, 9474, texGenParams, 0);
    gl->glPopMatrix();
    if (MaterialManager::allows3DTextureMapping) {
        texGenParams[3] = (float)GlRenderer::animationClock * animSpeed;
        texGenParams[1] = 0.0f;
        texGenParams[0] = 0.0f;
        texGenParams[2] = 0.0f;
        gl->glTexGenfv(8194, 9473, texGenParams, 0);
    } else {
        int frameIndex = jvm::f2i(((float)GlRenderer::animationClock * animSpeed * 64.0f));
        gl->glBindTexture(3553, MaterialManager::waterfallTextures[frameIndex % 64]);
    }
    gl->glActiveTexture(33984);
}

void WaterfallMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(displayListId + 1);
}

void WaterfallMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(displayListId);
}

void WaterfallMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    displayListId = gl->glGenLists(2);
    gl->glNewList(displayListId, 4864);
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
    gl->glNewList(displayListId + 1, 4864);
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
