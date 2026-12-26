#include "graphics/WaterMaterialRenderer.h"

#include "config/GlobalConfig.h"
#include "graphics/FogManager.h"
#include "graphics/GlRenderer.h"
#include "graphics/MaterialManager.h"
#include "graphics/MaterialRenderer.h"
#include "platform/OpenGL.h"

namespace rt4 {

Array<float> WaterMaterialRenderer::waterColor = Array<float>{0.073f, 0.169f, 0.24f, 1.0f};
Array<float> WaterMaterialRenderer::waterSpecularColor = Array<float>{0.1f, 0.1f, 0.15f, 0.1f};

WaterMaterialRenderer::WaterMaterialRenderer() {
    texGenParams = Array<float>(4);
    createAlphaTexture();
    initDisplayLists();
}

Array<float> WaterMaterialRenderer::getWaterFogColor() {
    const float light = (FogManager::getLightingModelAmbient() + FogManager::getLight0Diffuse()) * 0.58823526f;
    const int lightColor = FogManager::getLightColor();
    Array<float> color(4);
    for (int i = 0; i < 3; i++) color[i] = waterColor[i] * ((lightColor >> (16 - i * 8) & 0xFF) / 255.0f) * light;
    color[3] = 1.0f;
    return color;
}

void WaterMaterialRenderer::setUnderwaterColor(int color) {
    waterColor[0] = (float)((color >> 16) & 0xFF) / 255.0f;
    waterColor[1] = (float)((color >> 8) & 0xFF) / 255.0f;
    waterColor[2] = (float)(color & 0xFF) / 255.0f;
    MaterialManager::resetArgument(3);
    MaterialManager::resetArgument(4);
}

void WaterMaterialRenderer::createAlphaTexture() {
    const uint8_t alpha[] = {0, 255};
    alphaTextureId = platform::OpenGl::newTexture();
    glBindTexture(GL_TEXTURE_1D, alphaTextureId);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_ALPHA, 2, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
}

void WaterMaterialRenderer::initDisplayLists() {
    displayListId = glGenLists(2);
    glNewList(displayListId, GL_COMPILE);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_CONSTANT);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 2.0f);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_CONSTANT);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
    glTexGenfv(GL_S, GL_OBJECT_PLANE, Array<float>{9.765625E-4f, 0.0f, 0.0f, 0.0f}.data());
    glTexGenfv(GL_T, GL_OBJECT_PLANE, Array<float>{0.0f, 0.0f, 9.765625E-4f, 0.0f}.data());
    glEnable(GL_TEXTURE_GEN_S);
    glEnable(GL_TEXTURE_GEN_T);
    if (MaterialManager::allows3DTextureMapping) {
        glBindTexture(GL_TEXTURE_3D, MaterialManager::texture3D);
        glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGenfv(GL_Q, GL_OBJECT_PLANE, Array<float>{0.0f, 0.0f, 0.0f, 1.0f}.data());
        glEnable(GL_TEXTURE_GEN_R);
        glEnable(GL_TEXTURE_GEN_Q);
        glEnable(GL_TEXTURE_3D);
    }
    glActiveTexture(GL_TEXTURE1);
    glEnable(GL_TEXTURE_1D);
    glBindTexture(GL_TEXTURE_1D, alphaTextureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_ALPHA, GL_TEXTURE);
    glEnable(GL_TEXTURE_GEN_S);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glPushMatrix();
    glLoadIdentity();
    glEndList();
    glNewList(displayListId + 1, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    glDisable(GL_TEXTURE_1D);
    glDisable(GL_TEXTURE_GEN_S);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_ALPHA, GL_CONSTANT);
    glActiveTexture(GL_TEXTURE0);
    glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_RGB, GL_PREVIOUS);
    glTexEnvf(GL_TEXTURE_ENV, GL_RGB_SCALE, 1.0f);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE1_ALPHA, GL_PREVIOUS);
    glDisable(GL_TEXTURE_GEN_S);
    glDisable(GL_TEXTURE_GEN_T);
    if (MaterialManager::allows3DTextureMapping) {
        glDisable(GL_TEXTURE_GEN_R);
        glDisable(GL_TEXTURE_GEN_Q);
        glDisable(GL_TEXTURE_3D);
    }
    glEndList();
}

void WaterMaterialRenderer::unbind() {
    glCallList(displayListId + 1);
}

void WaterMaterialRenderer::setArgument(int flags) {
    glActiveTexture(GL_TEXTURE1);
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, waterColor.data());
    glActiveTexture(GL_TEXTURE0);
    if ((flags & 0x1) == 1) {
        if (!MaterialManager::allows3DTextureMapping) {
            GlRenderer::setTextureId(MaterialManager::noise2DTextures[GlRenderer::animationClock * 64 / 100 % 64]);
        } else if (lastAnimationClock != GlRenderer::animationClock) {
            texGenParams[0] = 0.0f;
            texGenParams[1] = 0.0f;
            texGenParams[2] = 0.0f;
            texGenParams[3] = (float)GlRenderer::animationClock * 0.005f;
            glTexGenfv(GL_R, GL_OBJECT_PLANE, texGenParams.data());
            lastAnimationClock = GlRenderer::animationClock;
        }
    } else if (MaterialManager::allows3DTextureMapping) {
        texGenParams[0] = 0.0f;
        texGenParams[1] = 0.0f;
        texGenParams[2] = 0.0f;
        texGenParams[3] = 0.0f;
        glTexGenfv(GL_R, GL_OBJECT_PLANE, texGenParams.data());
    } else {
        GlRenderer::setTextureId(MaterialManager::noise2DTextures[0]);
    }
}

void WaterMaterialRenderer::bind() {
    GlRenderer::setTextureCombineRgbMode(2);
    GlRenderer::setTextureCombineAlphaMode(2);
    GlRenderer::resetTextureMatrix();
    glCallList(displayListId);
    float nearDist = 2662.4001f;
    nearDist += (float)(MaterialManager::cameraPitch - 128) * 0.5f;
    float max_ = (float)GlobalConfig::VIEW_DISTANCE - GlobalConfig::VIEW_FADE_DISTANCE;
    if (nearDist >= max_) {
        nearDist = max_ - 1.0f;
    }
    texGenParams[0] = 0.0f;
    texGenParams[1] = 0.0f;
    texGenParams[2] = 1.0f / (nearDist - max_);
    texGenParams[3] = nearDist / (nearDist - max_);
    glTexGenfv(GL_S, GL_EYE_PLANE, texGenParams.data());
    glPopMatrix();
    glActiveTexture(GL_TEXTURE0);
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, waterSpecularColor.data());
}

int WaterMaterialRenderer::getFlags() {
    return 15;
}

} // namespace rt4
