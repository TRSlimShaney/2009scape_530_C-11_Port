#include "rt4/UnderwaterMaterialRenderer.h"

#include "rt4/ColorUtils.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlTile.h"
#include "rt4/GlobalConfig.h"
#include "rt4/MaterialManager.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Rasteriser.h"
#include "rt4/SceneGraph.h"
#include "rt4/TextureProvider.h"
#include "rt4/Tile.h"
#include "rt4/WaterMaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

bool UnderwaterMaterialRenderer::use3DTexture = false;
int UnderwaterMaterialRenderer::underwaterDepthRange = 128;

UnderwaterMaterialRenderer::UnderwaterMaterialRenderer() {
    texGenParams = jvm::JArray<float>(4);
    if (GlRenderer::maxTextureUnits >= 2) {
        jvm::JArray<int> texIds = jvm::JArray<int>(1);
        jvm::JArray<int8_t> alphaData = jvm::JArray<int8_t>(8);
        int i = 0;
        while (i < 8) {
            [&]() -> int8_t { int seq1 = i++; return alphaData[seq1] = (int8_t)(i * 159 / 8 + 96); }();
        }
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glGenTextures(1, texIds, 0);
        gl->glBindTexture(3552, texIds[0]);
        gl->glTexImage1D(3552, 0, 6406, 8, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(alphaData)));
        gl->glTexParameteri(3552, 10241, 9729);
        gl->glTexParameteri(3552, 10240, 9729);
        gl->glTexParameteri(3552, 10242, 33071);
        alphaGradientTextureId = texIds[0];
        use3DTexture = GlRenderer::maxTextureUnits > 2 && GlRenderer::extTexture3dSupported;
        initDisplayLists();
    }
}

UnderwaterMaterialRenderer::~UnderwaterMaterialRenderer() {
}

int UnderwaterMaterialRenderer::getSecondaryTextureUnit() {
    return use3DTexture ? 33986 : 33985;
}

void UnderwaterMaterialRenderer::disableSecondaryTexCoordArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glClientActiveTexture(getSecondaryTextureUnit());
    gl->glDisableClientState(32888);
    gl->glClientActiveTexture(33984);
}

void UnderwaterMaterialRenderer::enableSecondaryTexCoordArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glClientActiveTexture(getSecondaryTextureUnit());
    gl->glEnableClientState(32888);
    gl->glClientActiveTexture(33984);
}

void UnderwaterMaterialRenderer::applyFogFade() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glDisableClientState(32886);
    GlRenderer::setLightingEnabled(false);
    gl->glDisable(2929);
    gl->glPushAttrib(128);
    gl->glFogf(2915, (float)GlobalConfig::VIEW_DISTANCE - (GlobalConfig::VIEW_FADE_DISTANCE * 2.0f));
    GlRenderer::disableDepthMask();
    try {
        for (int i = 0; i < SceneGraph::surfaceHdTiles[0].length(); i++) {
            jvm::Ref<GlTile> tile = SceneGraph::surfaceHdTiles[0][i];
            if (tile->texture >= 0 && Rasteriser::textureProvider->getMaterialType(tile->texture) == MaterialManager::WATER) {
                gl->glColor4fv(ColorUtils::getRgbFloat(tile->underwaterColor), 0);
                float f = 201.5f - (tile->blend ? 1.0f : 0.5f);
                tile->renderTiles(SceneGraph::tiles, f, true);
            }
        }
    } catch (const jvm::Exception&) {
    }
    gl->glEnableClientState(32886);
    GlRenderer::restoreLighting();
    gl->glEnable(2929);
    gl->glPopAttrib();
    GlRenderer::enableDepthMask();
}

void UnderwaterMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    displayListId = gl->glGenLists(2);
    gl->glNewList(displayListId, 4864);
    gl->glActiveTexture(33985);
    if (use3DTexture) {
        gl->glBindTexture(32879, MaterialManager::texture3D);
        gl->glTexEnvi(8960, 34161, 260);
        gl->glTexEnvi(8960, 34192, 768);
        gl->glTexEnvi(8960, 34162, 7681);
        gl->glTexEnvi(8960, 34184, 34168);
        gl->glTexGeni(8192, 9472, 9216);
        gl->glTexGeni(8194, 9472, 9216);
        gl->glTexGeni(8193, 9472, 9216);
        gl->glTexGeni(8195, 9472, 9217);
        gl->glTexGenfv(8195, 9473, jvm::JArray<float>{0.0f, 0.0f, 0.0f, 1.0f}, 0);
        gl->glEnable(3168);
        gl->glEnable(3169);
        gl->glEnable(3170);
        gl->glEnable(3171);
        gl->glEnable(32879);
        gl->glActiveTexture(33986);
        gl->glTexEnvi(8960, 8704, 34160);
    }
    gl->glBindTexture(3552, alphaGradientTextureId);
    gl->glTexEnvi(8960, 34161, 34165);
    gl->glTexEnvi(8960, 34176, 34166);
    gl->glTexEnvi(8960, 34178, 5890);
    gl->glTexEnvi(8960, 34162, 7681);
    gl->glTexEnvi(8960, 34184, 34168);
    gl->glTexGeni(8192, 9472, 9216);
    gl->glEnable(3552);
    gl->glEnable(3168);
    gl->glActiveTexture(33984);
    gl->glEndList();
    gl->glNewList(displayListId + 1, 4864);
    gl->glActiveTexture(33985);
    if (use3DTexture) {
        gl->glTexEnvi(8960, 34161, 8448);
        gl->glTexEnvi(8960, 34192, 768);
        gl->glTexEnvi(8960, 34162, 8448);
        gl->glTexEnvi(8960, 34184, 5890);
        gl->glDisable(3168);
        gl->glDisable(3169);
        gl->glDisable(3170);
        gl->glDisable(3171);
        gl->glDisable(32879);
        gl->glActiveTexture(33986);
        gl->glTexEnvi(8960, 8704, 8448);
    }
    gl->glTexEnvfv(8960, 8705, jvm::JArray<float>{0.0f, 1.0f, 0.0f, 1.0f}, 0);
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glTexEnvi(8960, 34178, 34166);
    gl->glTexEnvi(8960, 34162, 8448);
    gl->glTexEnvi(8960, 34184, 5890);
    gl->glDisable(3552);
    gl->glDisable(3168);
    gl->glActiveTexture(33984);
    gl->glEndList();
}

void UnderwaterMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(displayListId);
}

int UnderwaterMaterialRenderer::getFlags() {
    return 0;
}

void UnderwaterMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(displayListId + 1);
}

void UnderwaterMaterialRenderer::setArgument(int waterHeight) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glActiveTexture(33985);
    if (use3DTexture || (waterHeight >= 0)) {
        gl->glPushMatrix();
        gl->glLoadIdentity();
        gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        gl->glRotatef((float)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
        gl->glRotatef((float)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
        gl->glTranslatef((float)(-MaterialManager::cameraRenderX), (float)(-MaterialManager::cameraRenderZ), (float)(-MaterialManager::cameraRenderY));
        if (use3DTexture) {
            texGenParams[0] = 0.001f;
            texGenParams[1] = 9.0E-4f;
            texGenParams[2] = 0.0f;
            texGenParams[3] = 0.0f;
            gl->glTexGenfv(8192, 9474, texGenParams, 0);
            texGenParams[0] = 0.0f;
            texGenParams[1] = 9.0E-4f;
            texGenParams[2] = 0.001f;
            texGenParams[3] = 0.0f;
            gl->glTexGenfv(8193, 9474, texGenParams, 0);
            texGenParams[0] = 0.0f;
            texGenParams[1] = 0.0f;
            texGenParams[2] = 0.0f;
            texGenParams[3] = (float)GlRenderer::animationClock * 0.005f;
            gl->glTexGenfv(8194, 9474, texGenParams, 0);
            gl->glActiveTexture(33986);
        }
        gl->glTexEnvfv(8960, 8705, WaterMaterialRenderer::getWaterFogColor(), 0);
        if (waterHeight >= 0) {
            texGenParams[0] = 0.0f;
            texGenParams[1] = 1.0f / (float)underwaterDepthRange;
            texGenParams[2] = 0.0f;
            texGenParams[3] = (float)waterHeight * 1.0f / (float)underwaterDepthRange;
            gl->glTexGenfv(8192, 9474, texGenParams, 0);
            gl->glEnable(3168);
        } else {
            gl->glDisable(3168);
        }
        gl->glPopMatrix();
    } else {
        gl->glDisable(3168);
    }
    gl->glActiveTexture(33984);
}

} // namespace rt4
