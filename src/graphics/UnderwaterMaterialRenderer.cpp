#include "graphics/FogManager.h"
#include "graphics/UnderwaterMaterialRenderer.h"

#include "config/GlobalConfig.h"
#include "core/ColorUtils.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlTile.h"
#include "graphics/MaterialManager.h"
#include "graphics/MaterialRenderer.h"
#include "graphics/Rasteriser.h"
#include "graphics/TextureProvider.h"
#include "graphics/WaterMaterialRenderer.h"
#include "world/SceneGraph.h"
#include "world/Tile.h"
#include "platform/OpenGL.h"

namespace rt4 {

namespace {

// The colour as the scene's light makes it look, for OpenGL.
Array<float> litColor(int rgb) {
    const float light = (FogManager::getLightingModelAmbient() + FogManager::getLight0Diffuse()) * 0.58823526f;
    const int lightColor = FogManager::getLightColor();
    Array<float> color(4);
    for (int i = 0; i < 3; i++) {
        const int shift = 16 - i * 8;
        color[i] = light * (rgb >> shift & 0xFF) / 255.0f * ((lightColor >> shift & 0xFF) / 255.0f);
    }
    color[3] = 1.0f;
    return color;
}

} // namespace

bool UnderwaterMaterialRenderer::use3DTexture = false;
int UnderwaterMaterialRenderer::underwaterDepthRange = 128;

UnderwaterMaterialRenderer::UnderwaterMaterialRenderer() {
    texGenParams = Array<float>(4);
    if (GlRenderer::maxTextureUnits >= 2) {
        uint8_t alpha[8];
        for (int i = 0; i < 8; i++) alpha[i] = (uint8_t)((i + 1) * 159 / 8 + 96);
        alphaGradientTextureId = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_1D, alphaGradientTextureId);
        glTexImage1D(GL_TEXTURE_1D, 0, GL_ALPHA, 8, 0, GL_ALPHA, GL_UNSIGNED_BYTE, alpha);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        use3DTexture = GlRenderer::maxTextureUnits > 2 && GlRenderer::extTexture3dSupported;
        initDisplayLists();
    }
}

int UnderwaterMaterialRenderer::getSecondaryTextureUnit() {
    return use3DTexture ? GL_TEXTURE2 : GL_TEXTURE1;
}

void UnderwaterMaterialRenderer::disableSecondaryTexCoordArray() {
    glClientActiveTexture(getSecondaryTextureUnit());
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void UnderwaterMaterialRenderer::enableSecondaryTexCoordArray() {
    glClientActiveTexture(getSecondaryTextureUnit());
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glClientActiveTexture(GL_TEXTURE0);
}

void UnderwaterMaterialRenderer::applyFogFade() {
    glDisableClientState(GL_COLOR_ARRAY);
    GlRenderer::setLightingEnabled(false);
    glDisable(GL_DEPTH_TEST);
    glPushAttrib(GL_FOG_BIT);
    glFogf(GL_FOG_START, (float)GlobalConfig::VIEW_DISTANCE - (GlobalConfig::VIEW_FADE_DISTANCE * 2.0f));
    GlRenderer::disableDepthMask();
    try {
        for (int i = 0; i < SceneGraph::surfaceHdTiles[0].length(); i++) {
            Ref<GlTile> tile = SceneGraph::surfaceHdTiles[0][i];
            if (tile->texture >= 0 && Rasteriser::textureProvider->getMaterialType(tile->texture) == MaterialManager::WATER) {
                glColor4fv(litColor(tile->underwaterColor).data());
                float f = 201.5f - (tile->blend ? 1.0f : 0.5f);
                tile->renderTiles(SceneGraph::tiles, f, true);
            }
        }
    } catch (const jvm::Exception&) {
    }
    glEnableClientState(GL_COLOR_ARRAY);
    GlRenderer::restoreLighting();
    glEnable(GL_DEPTH_TEST);
    glPopAttrib();
    GlRenderer::enableDepthMask();
}

void UnderwaterMaterialRenderer::initDisplayLists() {
    displayListId = glGenLists(2);
    glNewList(displayListId, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    if (use3DTexture) {
        glBindTexture(GL_TEXTURE_3D, MaterialManager::texture3D);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_ADD);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
        glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
        glTexGeni(GL_R, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
        glTexGeni(GL_T, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
        glTexGeni(GL_Q, GL_TEXTURE_GEN_MODE, GL_OBJECT_LINEAR);
        glTexGenfv(GL_Q, GL_OBJECT_PLANE, Array<float>{0.0f, 0.0f, 0.0f, 1.0f}.data());
        glEnable(GL_TEXTURE_GEN_S);
        glEnable(GL_TEXTURE_GEN_T);
        glEnable(GL_TEXTURE_GEN_R);
        glEnable(GL_TEXTURE_GEN_Q);
        glEnable(GL_TEXTURE_3D);
        glActiveTexture(GL_TEXTURE2);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_COMBINE);
    }
    glBindTexture(GL_TEXTURE_1D, alphaGradientTextureId);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_INTERPOLATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_REPLACE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_PREVIOUS);
    glTexGeni(GL_S, GL_TEXTURE_GEN_MODE, GL_EYE_LINEAR);
    glEnable(GL_TEXTURE_1D);
    glEnable(GL_TEXTURE_GEN_S);
    glActiveTexture(GL_TEXTURE0);
    glEndList();
    glNewList(displayListId + 1, GL_COMPILE);
    glActiveTexture(GL_TEXTURE1);
    if (use3DTexture) {
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_OPERAND0_RGB, GL_SRC_COLOR);
        glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
        glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
        glDisable(GL_TEXTURE_GEN_S);
        glDisable(GL_TEXTURE_GEN_T);
        glDisable(GL_TEXTURE_GEN_R);
        glDisable(GL_TEXTURE_GEN_Q);
        glDisable(GL_TEXTURE_3D);
        glActiveTexture(GL_TEXTURE2);
        glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    }
    glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, Array<float>{0.0f, 1.0f, 0.0f, 1.0f}.data());
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_RGB, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_RGB, GL_TEXTURE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE2_RGB, GL_CONSTANT);
    glTexEnvi(GL_TEXTURE_ENV, GL_COMBINE_ALPHA, GL_MODULATE);
    glTexEnvi(GL_TEXTURE_ENV, GL_SOURCE0_ALPHA, GL_TEXTURE);
    glDisable(GL_TEXTURE_1D);
    glDisable(GL_TEXTURE_GEN_S);
    glActiveTexture(GL_TEXTURE0);
    glEndList();
}

void UnderwaterMaterialRenderer::bind() {
    glCallList(displayListId);
}

int UnderwaterMaterialRenderer::getFlags() {
    return 0;
}

void UnderwaterMaterialRenderer::unbind() {
    glCallList(displayListId + 1);
}

void UnderwaterMaterialRenderer::setArgument(int waterHeight) {
    glActiveTexture(GL_TEXTURE1);
    if (use3DTexture || (waterHeight >= 0)) {
        glPushMatrix();
        glLoadIdentity();
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        glRotatef((float)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
        glRotatef((float)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
        glTranslatef((float)(-MaterialManager::cameraRenderX), (float)(-MaterialManager::cameraRenderZ), (float)(-MaterialManager::cameraRenderY));
        if (use3DTexture) {
            texGenParams[0] = 0.001f;
            texGenParams[1] = 9.0E-4f;
            texGenParams[2] = 0.0f;
            texGenParams[3] = 0.0f;
            glTexGenfv(GL_S, GL_EYE_PLANE, texGenParams.data());
            texGenParams[0] = 0.0f;
            texGenParams[1] = 9.0E-4f;
            texGenParams[2] = 0.001f;
            texGenParams[3] = 0.0f;
            glTexGenfv(GL_T, GL_EYE_PLANE, texGenParams.data());
            texGenParams[0] = 0.0f;
            texGenParams[1] = 0.0f;
            texGenParams[2] = 0.0f;
            texGenParams[3] = (float)GlRenderer::animationClock * 0.005f;
            glTexGenfv(GL_R, GL_EYE_PLANE, texGenParams.data());
            glActiveTexture(GL_TEXTURE2);
        }
        glTexEnvfv(GL_TEXTURE_ENV, GL_TEXTURE_ENV_COLOR, WaterMaterialRenderer::getWaterFogColor().data());
        if (waterHeight >= 0) {
            texGenParams[0] = 0.0f;
            texGenParams[1] = 1.0f / (float)underwaterDepthRange;
            texGenParams[2] = 0.0f;
            texGenParams[3] = (float)waterHeight * 1.0f / (float)underwaterDepthRange;
            glTexGenfv(GL_S, GL_EYE_PLANE, texGenParams.data());
            glEnable(GL_TEXTURE_GEN_S);
        } else {
            glDisable(GL_TEXTURE_GEN_S);
        }
        glPopMatrix();
    } else {
        glDisable(GL_TEXTURE_GEN_S);
    }
    glActiveTexture(GL_TEXTURE0);
}

} // namespace rt4
