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
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.<init>()");
    /* Java:
    {
        if (GlRenderer.maxTextureUnits >= 2) {
            int[] texIds = new int[1];
            byte[] alphaData = new byte[8];
            int i = 0;
            while (i < 8) {
                alphaData[i++] = (byte) (i * 159 / 8 + 96);
            }
            GL2 gl = GlRenderer.gl;
            gl.glGenTextures(1, texIds, 0);
            gl.glBindTexture(GL2.GL_TEXTURE_1D, texIds[0]);
            gl.glTexImage1D(GL2.GL_TEXTURE_1D, 0, GL2.GL_ALPHA, 8, 0, GL2.GL_ALPHA, GL2.GL_UNSIGNED_BYTE, ByteBuffer.wrap(alphaData));
            gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_1D, GL2.GL_TEXTURE_WRAP_S, GL2.GL_CLAMP_TO_EDGE);
            this.alphaGradientTextureId = texIds[0];
            use3DTexture = GlRenderer.maxTextureUnits > 2 && GlRenderer.extTexture3dSupported;
            this.initDisplayLists();
        }
    }
    */
}

UnderwaterMaterialRenderer::~UnderwaterMaterialRenderer() {
}

// client!wg.e ()I
jint UnderwaterMaterialRenderer::getSecondaryTextureUnit() {
    return UnderwaterMaterialRenderer::use3DTexture ? 33986 : 33985;
}

// client!wg.f ()V
void UnderwaterMaterialRenderer::disableSecondaryTexCoordArray() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.disableSecondaryTexCoordArray()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glClientActiveTexture(getSecondaryTextureUnit());
        gl.glDisableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        gl.glClientActiveTexture(GL2.GL_TEXTURE0);
    }
    */
}

// client!wg.g ()V
void UnderwaterMaterialRenderer::enableSecondaryTexCoordArray() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.enableSecondaryTexCoordArray()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glClientActiveTexture(getSecondaryTextureUnit());
        gl.glEnableClientState(GL2.GL_TEXTURE_COORD_ARRAY);
        gl.glClientActiveTexture(GL2.GL_TEXTURE0);
    }
    */
}

// client!mf.a ()V
void UnderwaterMaterialRenderer::applyFogFade() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.applyFogFade()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glDisableClientState(GL2.GL_COLOR_ARRAY);
        GlRenderer.setLightingEnabled(false);
        gl.glDisable(GL2.GL_DEPTH_TEST);
        gl.glPushAttrib(GL2.GL_FOG_BIT);
        gl.glFogf(GL2.GL_FOG_START, (float) GlobalConfig.VIEW_DISTANCE - (GlobalConfig.VIEW_FADE_DISTANCE * 2.0f));
        GlRenderer.disableDepthMask();
        try {
            for (int i = 0; i < SceneGraph.surfaceHdTiles[0].length; i++) {
                GlTile tile = SceneGraph.surfaceHdTiles[0][i];
                if (tile.texture >= 0 && Rasteriser.textureProvider.getMaterialType(tile.texture) == MaterialManager.WATER) {
                    gl.glColor4fv(ColorUtils.getRgbFloat(tile.underwaterColor), 0);
                    float f = 201.5F - (tile.blend ? 1.0F : 0.5F);
                    tile.renderTiles(SceneGraph.tiles, f, true);
                }
            }
        } catch (Exception ignored) {
        }
        gl.glEnableClientState(GL2.GL_COLOR_ARRAY);
        GlRenderer.restoreLighting();
        gl.glEnable(GL2.GL_DEPTH_TEST);
        gl.glPopAttrib();
        GlRenderer.enableDepthMask();
    }
    */
}

// client!wg.d ()V
void UnderwaterMaterialRenderer::initDisplayLists() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.initDisplayLists()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        this.displayListId = gl.glGenLists(2);
        gl.glNewList(this.displayListId, GL2.GL_COMPILE);
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        if (use3DTexture) {
            gl.glBindTexture(GL2.GL_TEXTURE_3D, MaterialManager.texture3D);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_ADD);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_COLOR);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_REPLACE);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_PREVIOUS);
            gl.glTexGeni(GL2.GL_S, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_EYE_LINEAR);
            gl.glTexGeni(GL2.GL_R, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_EYE_LINEAR);
            gl.glTexGeni(GL2.GL_T, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_EYE_LINEAR);
            gl.glTexGeni(GL2.GL_Q, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_OBJECT_LINEAR);
            gl.glTexGenfv(GL2.GL_Q, GL2.GL_OBJECT_PLANE, new float[]{0.0F, 0.0F, 0.0F, 1.0F}, 0);
            gl.glEnable(GL2.GL_TEXTURE_GEN_S);
            gl.glEnable(GL2.GL_TEXTURE_GEN_T);
            gl.glEnable(GL2.GL_TEXTURE_GEN_R);
            gl.glEnable(GL2.GL_TEXTURE_GEN_Q);
            gl.glEnable(GL2.GL_TEXTURE_3D);
            gl.glActiveTexture(GL2.GL_TEXTURE2);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_COMBINE);
        }
        gl.glBindTexture(GL2.GL_TEXTURE_1D, this.alphaGradientTextureId);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_INTERPOLATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_RGB, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_REPLACE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_PREVIOUS);
        gl.glTexGeni(GL2.GL_S, GL2.GL_TEXTURE_GEN_MODE, GL2.GL_EYE_LINEAR);
        gl.glEnable(GL2.GL_TEXTURE_1D);
        gl.glEnable(GL2.GL_TEXTURE_GEN_S);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        gl.glEndList();
        gl.glNewList(this.displayListId + 1, GL2.GL_COMPILE);
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        if (use3DTexture) {
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_OPERAND0_RGB, GL2.GL_SRC_COLOR);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_TEXTURE);
            gl.glDisable(GL2.GL_TEXTURE_GEN_S);
            gl.glDisable(GL2.GL_TEXTURE_GEN_T);
            gl.glDisable(GL2.GL_TEXTURE_GEN_R);
            gl.glDisable(GL2.GL_TEXTURE_GEN_Q);
            gl.glDisable(GL2.GL_TEXTURE_3D);
            gl.glActiveTexture(GL2.GL_TEXTURE2);
            gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_MODE, GL2.GL_MODULATE);
        }
        gl.glTexEnvfv(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_COLOR, new float[]{0.0F, 1.0F, 0.0F, 1.0F}, 0);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_RGB, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_RGB, GL2.GL_TEXTURE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC2_RGB, GL2.GL_CONSTANT);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_COMBINE_ALPHA, GL2.GL_MODULATE);
        gl.glTexEnvi(GL2.GL_TEXTURE_ENV, GL2.GL_SRC0_ALPHA, GL2.GL_TEXTURE);
        gl.glDisable(GL2.GL_TEXTURE_1D);
        gl.glDisable(GL2.GL_TEXTURE_GEN_S);
        gl.glActiveTexture(GL2.GL_TEXTURE0);
        gl.glEndList();
    }
    */
}

// client!wg.b ()V
void UnderwaterMaterialRenderer::bind() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.bind()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glCallList(this.displayListId);
    }
    */
}

// client!wg.c ()I
jint UnderwaterMaterialRenderer::getFlags() {
    return 0;
}

// client!wg.a ()V
void UnderwaterMaterialRenderer::unbind() {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.unbind()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glCallList(this.displayListId + 1);
    }
    */
}

// client!wg.a (I)V
void UnderwaterMaterialRenderer::setArgument(jint waterHeight) {
    RT4_NOT_PORTED("UnderwaterMaterialRenderer.setArgument(int)");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        gl.glActiveTexture(GL2.GL_TEXTURE1);
        if (use3DTexture || waterHeight >= 0) {
            gl.glPushMatrix();
            gl.glLoadIdentity();
            gl.glRotatef(180.0F, 1.0F, 0.0F, 0.0F);
            gl.glRotatef((float) MaterialManager.cameraPitch * 360.0F / 2048.0F, 1.0F, 0.0F, 0.0F);
            gl.glRotatef((float) MaterialManager.cameraYaw * 360.0F / 2048.0F, 0.0F, 1.0F, 0.0F);
            gl.glTranslatef((float) -MaterialManager.cameraRenderX, (float) -MaterialManager.cameraRenderZ, (float) -MaterialManager.cameraRenderY);
            if (use3DTexture) {
                this.texGenParams[0] = 0.001F;
                this.texGenParams[1] = 9.0E-4F;
                this.texGenParams[2] = 0.0F;
                this.texGenParams[3] = 0.0F;
                gl.glTexGenfv(GL2.GL_S, GL2.GL_EYE_PLANE, this.texGenParams, 0);
                this.texGenParams[0] = 0.0F;
                this.texGenParams[1] = 9.0E-4F;
                this.texGenParams[2] = 0.001F;
                this.texGenParams[3] = 0.0F;
                gl.glTexGenfv(GL2.GL_T, GL2.GL_EYE_PLANE, this.texGenParams, 0);
                this.texGenParams[0] = 0.0F;
                this.texGenParams[1] = 0.0F;
                this.texGenParams[2] = 0.0F;
                this.texGenParams[3] = (float) GlRenderer.animationClock * 0.005F;
                gl.glTexGenfv(GL2.GL_R, GL2.GL_EYE_PLANE, this.texGenParams, 0);
                gl.glActiveTexture(GL2.GL_TEXTURE2);
            }
            gl.glTexEnvfv(GL2.GL_TEXTURE_ENV, GL2.GL_TEXTURE_ENV_COLOR, WaterMaterialRenderer.getWaterFogColor(), 0);
            if (waterHeight >= 0) {
                this.texGenParams[0] = 0.0F;
                this.texGenParams[1] = 1.0F / (float) underwaterDepthRange;
                this.texGenParams[2] = 0.0F;
                this.texGenParams[3] = (float) waterHeight * 1.0F / (float) underwaterDepthRange;
                gl.glTexGenfv(GL2.GL_S, GL2.GL_EYE_PLANE, this.texGenParams, 0);
                gl.glEnable(GL2.GL_TEXTURE_GEN_S);
            } else {
                gl.glDisable(GL2.GL_TEXTURE_GEN_S);
            }
            gl.glPopMatrix();
        } else {
            gl.glDisable(GL2.GL_TEXTURE_GEN_S);
        }
        gl.glActiveTexture(GL2.GL_TEXTURE0);
    }
    */
}


} // namespace rt4
