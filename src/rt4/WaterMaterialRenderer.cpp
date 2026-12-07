// rt4/WaterMaterialRenderer.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/WaterMaterialRenderer.h"

#include "rt4/ColorUtils.h"
#include "rt4/FogManager.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/MaterialManager.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- WaterMaterialRenderer -------------------------------------------------

jvm::JArray<jfloat> WaterMaterialRenderer::waterColor;
jvm::JArray<jfloat> WaterMaterialRenderer::waterSpecularColor;

// client!pd.<init> ()V
WaterMaterialRenderer::WaterMaterialRenderer() {
    this->texGenParams = jvm::JArray<jfloat>(4);  // field initializer
    this->createAlphaTexture();
    this->initDisplayLists();
}

WaterMaterialRenderer::~WaterMaterialRenderer() {
}

// client!jj.a (B)[F
jvm::JArray<jfloat> WaterMaterialRenderer::getWaterFogColor() {
    jfloat ambient = [&]() -> jfloat { jfloat seq1 = FogManager::getLightingModelAmbient(); return seq1 + FogManager::getLight0Diffuse(); }();
    jint lightColor = FogManager::getLightColor();
    jfloat r = (jfloat)((lightColor >> 16) & 0xFF) / 255.0f;
    ColorUtils::rgbaBuffer[3] = 1.0f;
    jfloat g = (jfloat)((lightColor >> 8) & 0xFF) / 255.0f;
    jfloat scale = 0.58823526f;
    jfloat b = (jfloat)(lightColor & 0xFF) / 255.0f;
    ColorUtils::rgbaBuffer[2] = WaterMaterialRenderer::waterColor[2] * b * scale * ambient;
    ColorUtils::rgbaBuffer[0] = WaterMaterialRenderer::waterColor[0] * r * scale * ambient;
    ColorUtils::rgbaBuffer[1] = ambient * scale * g * WaterMaterialRenderer::waterColor[1];
    return ColorUtils::rgbaBuffer;
}

// client!bk.a (BI)V
void WaterMaterialRenderer::setUnderwaterColor(jint color) {
    WaterMaterialRenderer::waterColor[0] = (jfloat)((color >> 16) & 0xFF) / 255.0f;
    WaterMaterialRenderer::waterColor[1] = (jfloat)((color >> 8) & 0xFF) / 255.0f;
    WaterMaterialRenderer::waterColor[2] = (jfloat)(color & 0xFF) / 255.0f;
    MaterialManager::resetArgument(3);
    MaterialManager::resetArgument(4);
}

// client!pd.d ()V
void WaterMaterialRenderer::createAlphaTexture() {
    jvm::JArray<jbyte> alphaData = jvm::JArray<jbyte>{(jbyte)0, (jbyte)-1};
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    jvm::JArray<jint> texIds = jvm::JArray<jint>(1);
    gl->glGenTextures(1, texIds, 0);
    gl->glBindTexture(3552, texIds[0]);
    gl->glTexImage1D(3552, 0, 6406, 2, 0, 6406, 5121, jvm::Ref<jext::java_nio_Buffer>(jext::java_nio_ByteBuffer::wrap(alphaData)));
    gl->glTexParameteri(3552, 10241, 9729);
    gl->glTexParameteri(3552, 10240, 9729);
    gl->glTexParameteri(3552, 10242, 33071);
    this->alphaTextureId = texIds[0];
}

// client!pd.f ()V
void WaterMaterialRenderer::initDisplayLists() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    this->displayListId = gl->glGenLists(2);
    gl->glNewList(this->displayListId, 4864);
    gl->glTexEnvi(8960, 34192, 768);
    gl->glTexEnvi(8960, 34177, 34166);
    gl->glTexEnvf(8960, 34163, 2.0f);
    gl->glTexEnvi(8960, 34185, 34166);
    gl->glTexGeni(8192, 9472, 9217);
    gl->glTexGeni(8193, 9472, 9217);
    gl->glTexGenfv(8192, 9473, jvm::JArray<jfloat>{9.765625E-4f, 0.0f, 0.0f, 0.0f}, 0);
    gl->glTexGenfv(8193, 9473, jvm::JArray<jfloat>{0.0f, 0.0f, 9.765625E-4f, 0.0f}, 0);
    gl->glEnable(3168);
    gl->glEnable(3169);
    if (MaterialManager::allows3DTextureMapping) {
        gl->glBindTexture(32879, MaterialManager::texture3D);
        gl->glTexGeni(8194, 9472, 9217);
        gl->glTexGeni(8195, 9472, 9217);
        gl->glTexGenfv(8195, 9473, jvm::JArray<jfloat>{0.0f, 0.0f, 0.0f, 1.0f}, 0);
        gl->glEnable(3170);
        gl->glEnable(3171);
        gl->glEnable(32879);
    }
    gl->glActiveTexture(33985);
    gl->glEnable(3552);
    gl->glBindTexture(3552, this->alphaTextureId);
    gl->glTexEnvi(8960, 34161, 34165);
    gl->glTexEnvi(8960, 34176, 34166);
    gl->glTexEnvi(8960, 34178, 5890);
    gl->glTexEnvi(8960, 34162, 34165);
    gl->glTexEnvi(8960, 34184, 34166);
    gl->glTexEnvi(8960, 34186, 5890);
    gl->glEnable(3168);
    gl->glTexGeni(8192, 9472, 9216);
    gl->glPushMatrix();
    gl->glLoadIdentity();
    gl->glEndList();
    gl->glNewList(this->displayListId + 1, 4864);
    gl->glActiveTexture(33985);
    gl->glDisable(3552);
    gl->glDisable(3168);
    gl->glTexEnvi(8960, 34161, 8448);
    gl->glTexEnvi(8960, 34176, 5890);
    gl->glTexEnvi(8960, 34178, 34166);
    gl->glTexEnvi(8960, 34162, 8448);
    gl->glTexEnvi(8960, 34184, 5890);
    gl->glTexEnvi(8960, 34186, 34166);
    gl->glActiveTexture(33984);
    gl->glTexEnvi(8960, 34192, 768);
    gl->glTexEnvi(8960, 34177, 34168);
    gl->glTexEnvf(8960, 34163, 1.0f);
    gl->glTexEnvi(8960, 34185, 34168);
    gl->glDisable(3168);
    gl->glDisable(3169);
    if (MaterialManager::allows3DTextureMapping) {
        gl->glDisable(3170);
        gl->glDisable(3171);
        gl->glDisable(32879);
    }
    gl->glEndList();
}

// client!pd.a ()V
void WaterMaterialRenderer::unbind() {
    GlRenderer::gl->glCallList(this->displayListId + 1);
}

// client!pd.a (I)V
void WaterMaterialRenderer::setArgument(jint flags) {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    gl->glActiveTexture(33985);
    gl->glTexEnvfv(8960, 8705, WaterMaterialRenderer::waterColor, 0);
    gl->glActiveTexture(33984);
    if ((flags & 0x1) == 1) {
        if (!MaterialManager::allows3DTextureMapping) {
            GlRenderer::setTextureId(MaterialManager::noise2DTextures[GlRenderer::animationClock * 64 / 100 % 64]);
        } else if (this->lastAnimationClock != GlRenderer::animationClock) {
            this->texGenParams[0] = 0.0f;
            this->texGenParams[1] = 0.0f;
            this->texGenParams[2] = 0.0f;
            this->texGenParams[3] = (jfloat)GlRenderer::animationClock * 0.005f;
            gl->glTexGenfv(8194, 9473, this->texGenParams, 0);
            this->lastAnimationClock = GlRenderer::animationClock;
        }
    } else if (MaterialManager::allows3DTextureMapping) {
        this->texGenParams[0] = 0.0f;
        this->texGenParams[1] = 0.0f;
        this->texGenParams[2] = 0.0f;
        this->texGenParams[3] = 0.0f;
        gl->glTexGenfv(8194, 9473, this->texGenParams, 0);
    } else {
        GlRenderer::setTextureId(MaterialManager::noise2DTextures[0]);
    }
}

// client!pd.b ()V
void WaterMaterialRenderer::bind() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    GlRenderer::setTextureCombineRgbMode(2);
    GlRenderer::setTextureCombineAlphaMode(2);
    GlRenderer::resetTextureMatrix();
    gl->glCallList(this->displayListId);
    jfloat nearDist = 2662.4001f;
    nearDist += (jfloat)(MaterialManager::cameraPitch - 128) * 0.5f;
    jfloat max_ = (jfloat)GlobalConfig::VIEW_DISTANCE - GlobalConfig::VIEW_FADE_DISTANCE;
    if (nearDist >= max_) {
        nearDist = max_ - 1.0f;
    }
    this->texGenParams[0] = 0.0f;
    this->texGenParams[1] = 0.0f;
    this->texGenParams[2] = 1.0f / (nearDist - max_);
    this->texGenParams[3] = nearDist / (nearDist - max_);
    gl->glTexGenfv(8192, 9474, this->texGenParams, 0);
    gl->glPopMatrix();
    gl->glActiveTexture(33984);
    gl->glTexEnvfv(8960, 8705, WaterMaterialRenderer::waterSpecularColor, 0);
}

// client!pd.c ()I
jint WaterMaterialRenderer::getFlags() {
    return 15;
}

// static initializers, in Java's textual order
void WaterMaterialRenderer::clinit() {
    waterColor = jvm::JArray<jfloat>{0.073f, 0.169f, 0.24f, 1.0f};
    waterSpecularColor = jvm::JArray<jfloat>{0.1f, 0.1f, 0.15f, 0.1f};
}


} // namespace rt4
