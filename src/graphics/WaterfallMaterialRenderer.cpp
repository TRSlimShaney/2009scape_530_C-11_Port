#include "graphics/WaterfallMaterialRenderer.h"

#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/MaterialRenderer.h"
#include "platform/OpenGL.h"

namespace rt4 {

WaterfallMaterialRenderer::WaterfallMaterialRenderer() {
    texGenParams = Array<float>(4);
    initDisplayLists();
}

int WaterfallMaterialRenderer::getFlags() {
    return 0;
}

void WaterfallMaterialRenderer::setArgument(int flags) {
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
    glActiveTexture(GL_TEXTURE1);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
    glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
    glRotatef((float)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
    glRotatef((float)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef((float)(-MaterialManager::cameraRenderX), (float)(-MaterialManager::cameraRenderZ), (float)(-MaterialManager::cameraRenderY));
    glTexGenfv(GL_S, GL_EYE_PLANE, texGenParams.data());
    texGenParams[3] = scrollSpeed * (float)GlRenderer::animationClock;
    texGenParams[0] = 0.0f;
    texGenParams[2] = 0.0f;
    texGenParams[1] = texScale;
    glTexGenfv(GL_T, GL_EYE_PLANE, texGenParams.data());
    glPopMatrix();
    if (MaterialManager::allows3DTextureMapping) {
        texGenParams[3] = (float)GlRenderer::animationClock * animSpeed;
        texGenParams[1] = 0.0f;
        texGenParams[0] = 0.0f;
        texGenParams[2] = 0.0f;
        glTexGenfv(GL_R, GL_OBJECT_PLANE, texGenParams.data());
    } else {
        int frameIndex = truncToInt((float)GlRenderer::animationClock * animSpeed * 64.0f);
        glBindTexture(GL_TEXTURE_2D, MaterialManager::waterfallTextures[frameIndex % 64]);
    }
    glActiveTexture(GL_TEXTURE0);
}

void WaterfallMaterialRenderer::unbind() {
    glCallList(displayListId + 1);
}

void WaterfallMaterialRenderer::bind() {
    glCallList(displayListId);
}

void WaterfallMaterialRenderer::initDisplayLists() {
    displayListId = glGenLists(2);
    glNewList(displayListId, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    if (MaterialManager::allows3DTextureMapping) {
        glBindTexture(GL_TEXTURE_3D, MaterialManager::waterfallTextureId);
        glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glEnable(GL_TEXTURE_GEN_R);
        glEnable(GL_TEXTURE_3D);
    } else {
        glEnable(GL_TEXTURE_2D);
    }
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    glActiveTexture(GL_TEXTURE0);
    glEndList();
    glNewList(displayListId + 1, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    if (MaterialManager::allows3DTextureMapping) {
        glDisable(GL_TEXTURE_3D);
        glDisable(GL_TEXTURE_GEN_R);
    } else {
        glDisable(GL_TEXTURE_2D);
    }
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    glActiveTexture(GL_TEXTURE0);
    glEndList();
}

} // namespace rt4
