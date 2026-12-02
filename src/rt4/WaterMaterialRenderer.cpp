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
    RT4_NOT_PORTED("WaterMaterialRenderer.createAlphaTexture()");
    /* Java:
    {
        byte[] alphaData = new byte[]{0, -1};
        GL2 gl = GlRenderer.gl;
        int[] texIds = new int[1];
        gl.glGenTextures(1, texIds, 0);
        gl.glBindTexture(GL2.GL_TEXTURE_1D, texIds[0]);
        gl.glTexImage1D(GL2.GL_TEXTURE_1D, 0, GL2.GL_ALPHA, 2, 0, GL2.GL_ALPHA, GL2.GL_UNSIGNED_BYTE, ByteBuffer.wrap(alphaData));
        gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
        gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
        gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_CLAMP_TO_EDGE);
        this.alphaTextureId = texIds[0];
    }
    */
}

// client!pd.f ()V
void WaterMaterialRenderer::initDisplayLists() {
    RT4_NOT_PORTED("WaterMaterialRenderer.initDisplayLists()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        this.displayListId = gl.glGenLists(2);
        gl.glNewList(this.displayListId, GL2.GL_COMPILE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_COLOR);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC1_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvf(GL2.GL_TEXTURE_ENV, GL2.GL_RGB_SCALE, 2.0F);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2GL3.GL_SRC1_ALPHA, GL2.GL_CONSTANT);
        gl.glTexGeni(GL2.GL_S, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_OBJECT_LINEAR);
        gl.glTexGeni(GL2.GL_T, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_OBJECT_LINEAR);
        gl.glTexGenfv(GL2.GL_S, GL2.GL_OBJECT_PLANE, new float[]{9.765625E-4F, 0.0F, 0.0F, 0.0F}, 0);
        gl.glTexGenfv(GL2.GL_T, GL2.GL_OBJECT_PLANE, new float[]{0.0F, 0.0F, 9.765625E-4F, 0.0F}, 0);
        gl.glEnable(GL2.GL_TEXTURE_GEN_S);
        gl.glEnable(GL2.GL_TEXTURE_GEN_T);
        if (MaterialManager.allows3DTextureMapping) {
            gl.glBindTexture(GL2.GL_TEXTURE_3D, MaterialManager.texture3D);
            gl.glTexGeni(GL2.GL_R, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_OBJECT_LINEAR);
            gl.glTexGeni(GL2.GL_Q, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_OBJECT_LINEAR);
            gl.glTexGenfv(GL2.GL_Q, GL2.GL_OBJECT_PLANE, new float[]{0.0F, 0.0F, 0.0F, 1.0F}, 0);
            gl.glEnable(GL2.GL_TEXTURE_GEN_R);
            gl.glEnable(GL2.GL_TEXTURE_GEN_Q);
            gl.glEnable(GL2.GL_TEXTURE_3D);
        }
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glEnable(GL2.GL_TEXTURE_1D);
        gl.glBindTexture(GL2.GL_TEXTURE_1D, this.alphaTextureId);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_INTERPOLATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_RGB, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_INTERPOLATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_ALPHA, GL2.GL_TEXTURE);
        gl.glEnable(GL2.GL_TEXTURE_GEN_S);
        gl.glTexGeni(GL2.GL_S, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_EYE_LINEAR);
        gl.glPushMatrix();
        gl.glLoadIdentity();
        gl.glEndList();
        gl.glNewList(this.displayListId + 1, GL2.GL_COMPILE);
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glDisable(GL2.GL_TEXTURE_1D);
        gl.glDisable(GL2.GL_TEXTURE_GEN_S);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_ALPHA, GL2.GL_CONSTANT);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_COLOR);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC1_RGB, GL2.GL_PREVIOUS);
        gl.glTexEnvf(GL2.GL_TEXTURE_ENV, GL2.GL_RGB_SCALE, 1.0F);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2GL3.GL_SRC1_ALPHA, GL2.GL_PREVIOUS);
        gl.glDisable(GL2.GL_TEXTURE_GEN_S);
        gl.glDisable(GL2.GL_TEXTURE_GEN_T);
        if (MaterialManager.allows3DTextureMapping) {
            gl.glDisable(GL2.GL_TEXTURE_GEN_R);
            gl.glDisable(GL2.GL_TEXTURE_GEN_Q);
            gl.glDisable(GL2.GL_TEXTURE_3D);
        }
        gl.glEndList();
    }
    */
}

// client!pd.a ()V
void WaterMaterialRenderer::unbind() {
    RT4_NOT_PORTED("WaterMaterialRenderer.unbind()");
    /* Java:
    {
        GlRenderer.gl.glCallList(this.displayListId + 1);
    }
    */
}

// client!pd.a (I)V
void WaterMaterialRenderer::setArgument(jint flags) {
    RT4_NOT_PORTED("WaterMaterialRenderer.setArgument(int)");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        gl.glTexEnvfv(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_COLOR, waterColor, 0);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        if ((flags & 0x1) == 1) {
            if (!MaterialManager.allows3DTextureMapping) {
                GlRenderer.setTextureId(MaterialManager.noise2DTextures[GlRenderer.animationClock * 64 / 100 % 64]);
            } else if (this.lastAnimationClock != GlRenderer.animationClock) {
                this.texGenParams[0] = 0.0F;
                this.texGenParams[1] = 0.0F;
                this.texGenParams[2] = 0.0F;
                this.texGenParams[3] = (float) GlRenderer.animationClock * 0.005F;
                gl.glTexGenfv(GL2.GL_R, GL2.GL_OBJECT_PLANE, this.texGenParams, 0);
                this.lastAnimationClock = GlRenderer.animationClock;
            }
        } else if (MaterialManager.allows3DTextureMapping) {
            this.texGenParams[0] = 0.0F;
            this.texGenParams[1] = 0.0F;
            this.texGenParams[2] = 0.0F;
            this.texGenParams[3] = 0.0F;
            gl.glTexGenfv(GL2.GL_R, GL2.GL_OBJECT_PLANE, this.texGenParams, 0);
        } else {
            GlRenderer.setTextureId(MaterialManager.noise2DTextures[0]);
        }
    }
    */
}

// client!pd.b ()V
void WaterMaterialRenderer::bind() {
    RT4_NOT_PORTED("WaterMaterialRenderer.bind()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        GlRenderer.setTextureCombineRgbMode(2);
        GlRenderer.setTextureCombineAlphaMode(2);
        GlRenderer.resetTextureMatrix();
        gl.glCallList(this.displayListId);
        float nearDist = 2662.4001F;
        nearDist += (float) (MaterialManager.cameraPitch - 128) * 0.5F;
        float max = (float) GlobalConfig.VIEW_DISTANCE - GlobalConfig.VIEW_FADE_DISTANCE;
        if (nearDist >= max) {
            nearDist = max - 1.0f;
        }
        this.texGenParams[0] = 0.0F;
        this.texGenParams[1] = 0.0F;
        this.texGenParams[2] = 1.0F / (nearDist - max);
        this.texGenParams[3] = nearDist / (nearDist - max);
        gl.glTexGenfv(GL2.GL_S, GL2.GL_EYE_PLANE, this.texGenParams, 0);
        gl.glPopMatrix();
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        gl.glTexEnvfv(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_COLOR, waterSpecularColor, 0);
    }
    */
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
