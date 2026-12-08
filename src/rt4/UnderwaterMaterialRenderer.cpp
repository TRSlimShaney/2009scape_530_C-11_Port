// rt4/UnderwaterMaterialRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- UnderwaterMaterialRenderer --------------------------------------------

jboolean UnderwaterMaterialRenderer::use3DTexture = false;
jint UnderwaterMaterialRenderer::underwaterDepthRange = 128;

// client!wg.<init> ()V
UnderwaterMaterialRenderer::UnderwaterMaterialRenderer() {
    this->texGenParams = jvm::JArray<jfloat>(4);  // field initializer
    if (GlRenderer::maxTextureUnits >= 2) {
        jvm::JArray<jint> texIds = jvm::JArray<jint>(1);
        jvm::JArray<jbyte> alphaData = jvm::JArray<jbyte>(8);
        jint i = 0;
        while (i < 8) {
            [&]() -> jbyte { jint seq1 = i++; return alphaData[seq1] = (jbyte)(i * 159 / 8 + 96); }();
        }
        jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
        gl->glGenTextures(1, texIds, 0);
        gl->glBindTexture(3552, texIds[0]);
        gl->glTexImage1D(3552, 0, 6406, 8, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(alphaData)));
        gl->glTexParameteri(3552, 10241, 9729);
        gl->glTexParameteri(3552, 10240, 9729);
        gl->glTexParameteri(3552, 10242, 33071);
        this->alphaGradientTextureId = texIds[0];
        UnderwaterMaterialRenderer::use3DTexture = GlRenderer::maxTextureUnits > 2 && GlRenderer::extTexture3dSupported;
        this->initDisplayLists();
    }
}

UnderwaterMaterialRenderer::~UnderwaterMaterialRenderer() {
}

// client!wg.e ()I
jint UnderwaterMaterialRenderer::getSecondaryTextureUnit() {
    return UnderwaterMaterialRenderer::use3DTexture ? 33986 : 33985;
}

// client!wg.f ()V
void UnderwaterMaterialRenderer::disableSecondaryTexCoordArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
    gl->glDisableClientState(32888);
    gl->glClientActiveTexture(33984);
}

// client!wg.g ()V
void UnderwaterMaterialRenderer::enableSecondaryTexCoordArray() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glClientActiveTexture(UnderwaterMaterialRenderer::getSecondaryTextureUnit());
    gl->glEnableClientState(32888);
    gl->glClientActiveTexture(33984);
}

// client!mf.a ()V
void UnderwaterMaterialRenderer::applyFogFade() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glDisableClientState(32886);
    GlRenderer::setLightingEnabled(false);
    gl->glDisable(2929);
    gl->glPushAttrib(128);
    gl->glFogf(2915, (jfloat)GlobalConfig::VIEW_DISTANCE - (GlobalConfig::VIEW_FADE_DISTANCE * 2.0f));
    GlRenderer::disableDepthMask();
    try {
        for (jint i = 0; i < SceneGraph::surfaceHdTiles[0].length(); i++) {
            jvm::Ref<GlTile> tile = SceneGraph::surfaceHdTiles[0][i];
            if (tile->texture >= 0 && Rasteriser::textureProvider->getMaterialType(tile->texture) == MaterialManager::WATER) {
                gl->glColor4fv(ColorUtils::getRgbFloat(tile->underwaterColor), 0);
                jfloat f = 201.5f - (tile->blend ? 1.0f : 0.5f);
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

// client!wg.d ()V
void UnderwaterMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    this->displayListId = gl->glGenLists(2);
    gl->glNewList(this->displayListId, 4864);
    gl->glActiveTexture(33985);
    if (UnderwaterMaterialRenderer::use3DTexture) {
        gl->glBindTexture(32879, MaterialManager::texture3D);
        gl->glTexEnvi(8960, 34161, 260);
        gl->glTexEnvi(8960, 34192, 768);
        gl->glTexEnvi(8960, 34162, 7681);
        gl->glTexEnvi(8960, 34184, 34168);
        gl->glTexGeni(8192, 9472, 9216);
        gl->glTexGeni(8194, 9472, 9216);
        gl->glTexGeni(8193, 9472, 9216);
        gl->glTexGeni(8195, 9472, 9217);
        gl->glTexGenfv(8195, 9473, jvm::JArray<jfloat>{0.0f, 0.0f, 0.0f, 1.0f}, 0);
        gl->glEnable(3168);
        gl->glEnable(3169);
        gl->glEnable(3170);
        gl->glEnable(3171);
        gl->glEnable(32879);
        gl->glActiveTexture(33986);
        gl->glTexEnvi(8960, 8704, 34160);
    }
    gl->glBindTexture(3552, this->alphaGradientTextureId);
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
    gl->glNewList(this->displayListId + 1, 4864);
    gl->glActiveTexture(33985);
    if (UnderwaterMaterialRenderer::use3DTexture) {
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
    gl->glTexEnvfv(8960, 8705, jvm::JArray<jfloat>{0.0f, 1.0f, 0.0f, 1.0f}, 0);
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

// client!wg.b ()V
void UnderwaterMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(this->displayListId);
}

// client!wg.c ()I
jint UnderwaterMaterialRenderer::getFlags() {
    return 0;
}

// client!wg.a ()V
void UnderwaterMaterialRenderer::unbind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glCallList(this->displayListId + 1);
}

// client!wg.a (I)V
void UnderwaterMaterialRenderer::setArgument(jint waterHeight) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glActiveTexture(33985);
    if (UnderwaterMaterialRenderer::use3DTexture || (waterHeight >= 0)) {
        gl->glPushMatrix();
        gl->glLoadIdentity();
        gl->glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        gl->glRotatef((jfloat)MaterialManager::cameraPitch * 360.0f / 2048.0f, 1.0f, 0.0f, 0.0f);
        gl->glRotatef((jfloat)MaterialManager::cameraYaw * 360.0f / 2048.0f, 0.0f, 1.0f, 0.0f);
        gl->glTranslatef((jfloat)(-MaterialManager::cameraRenderX), (jfloat)(-MaterialManager::cameraRenderZ), (jfloat)(-MaterialManager::cameraRenderY));
        if (UnderwaterMaterialRenderer::use3DTexture) {
            this->texGenParams[0] = 0.001f;
            this->texGenParams[1] = 9.0E-4f;
            this->texGenParams[2] = 0.0f;
            this->texGenParams[3] = 0.0f;
            gl->glTexGenfv(8192, 9474, this->texGenParams, 0);
            this->texGenParams[0] = 0.0f;
            this->texGenParams[1] = 9.0E-4f;
            this->texGenParams[2] = 0.001f;
            this->texGenParams[3] = 0.0f;
            gl->glTexGenfv(8193, 9474, this->texGenParams, 0);
            this->texGenParams[0] = 0.0f;
            this->texGenParams[1] = 0.0f;
            this->texGenParams[2] = 0.0f;
            this->texGenParams[3] = (jfloat)GlRenderer::animationClock * 0.005f;
            gl->glTexGenfv(8194, 9474, this->texGenParams, 0);
            gl->glActiveTexture(33986);
        }
        gl->glTexEnvfv(8960, 8705, WaterMaterialRenderer::getWaterFogColor(), 0);
        if (waterHeight >= 0) {
            this->texGenParams[0] = 0.0f;
            this->texGenParams[1] = 1.0f / (jfloat)UnderwaterMaterialRenderer::underwaterDepthRange;
            this->texGenParams[2] = 0.0f;
            this->texGenParams[3] = (jfloat)waterHeight * 1.0f / (jfloat)UnderwaterMaterialRenderer::underwaterDepthRange;
            gl->glTexGenfv(8192, 9474, this->texGenParams, 0);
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
