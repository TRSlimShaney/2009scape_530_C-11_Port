// rt4/MaterialManager.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MaterialManager.h"

#include "rt4/FractalNoiseTexture.h"
#include "rt4/GlCleaner.h"
#include "rt4/GlRenderer.h"
#include "rt4/LiquidMaterialRenderer.h"
#include "rt4/MaterialRenderer.h"
#include "rt4/Preferences.h"
#include "rt4/RidgedNoiseTexture.h"
#include "rt4/SpecularMaterialRenderer.h"
#include "rt4/UnderwaterMaterialRenderer.h"
#include "rt4/UnlitMaterialRenderer.h"
#include "rt4/WaterMaterialRenderer.h"
#include "rt4/WaterfallMaterialRenderer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MaterialManager -------------------------------------------------------

constexpr jint MaterialManager::WATER;
jint MaterialManager::currentType = 0;
jboolean MaterialManager::renderingUnderwater = false;
jvm::JArray<jvm::Ref<MaterialRenderer> > MaterialManager::renderers;
jint MaterialManager::currentArg = 0;
jint MaterialManager::cameraRenderY;
jint MaterialManager::cameraYaw;
jint MaterialManager::cameraPitch;
jint MaterialManager::cameraRenderX;
jint MaterialManager::cameraRenderZ;
jboolean MaterialManager::allows3DTextureMapping;
jvm::JArray<jint> MaterialManager::waterfallTextures;
jvm::JArray<jint> MaterialManager::noise2DTextures;
jint MaterialManager::texture3D = -1;
jint MaterialManager::waterfallTextureId = -1;
jvm::Ref<jext::java_nio_ByteBuffer> MaterialManager::waterfallNoiseBuffer;
jvm::Ref<jext::java_nio_ByteBuffer> MaterialManager::textureBuffer;

MaterialManager::MaterialManager() {
}

MaterialManager::~MaterialManager() {
}

// client!cb.b (III)V
void MaterialManager::setMaterial(jint arg, jint type) {
    if (type == 4 && !Preferences::highWaterDetail) {
        type = 2;
        arg = 2;
    }
    if (MaterialManager::currentType != type) {
        if (MaterialManager::renderingUnderwater) {
            return;
        }
        if (MaterialManager::currentType != 0) {
            MaterialManager::renderers[MaterialManager::currentType]->unbind();
        }
        if (type != 0) {
            jvm::Ref<MaterialRenderer> renderer = MaterialManager::renderers[type];
            renderer->bind();
            renderer->setArgument(arg);
        }
        MaterialManager::currentType = type;
        MaterialManager::currentArg = arg;
    } else if (type != 0 && arg != MaterialManager::currentArg) {
        MaterialManager::renderers[type]->setArgument(arg);
        MaterialManager::currentArg = arg;
    }
}

// client!ka.b (II)V
void MaterialManager::resetArgument(jint type) {
    if (type == MaterialManager::currentType) {
        jvm::Ref<MaterialRenderer> renderer = MaterialManager::renderers[type];
        renderer->setArgument(MaterialManager::currentArg);
    }
}

// client!ef.a (I)I
jint MaterialManager::getFlags() {
    return MaterialManager::currentType == 0 ? 0 : MaterialManager::renderers[MaterialManager::currentType]->getFlags();
}

// client!nj.a (I)V
void MaterialManager::quit() {
    MaterialManager::renderers = nullptr;
    MaterialManager::deleteNoiseTextures();
}

// client!te.e (I)V
void MaterialManager::init() {
    MaterialManager::createNoiseTextures();
    MaterialManager::renderers = jvm::JArray<jvm::Ref<MaterialRenderer> >(7);
    MaterialManager::renderers[1] = jvm::jnew<SpecularMaterialRenderer>();
    MaterialManager::renderers[2] = jvm::jnew<LiquidMaterialRenderer>();
    MaterialManager::renderers[3] = jvm::jnew<UnderwaterMaterialRenderer>();
    MaterialManager::renderers[4] = jvm::jnew<WaterMaterialRenderer>();
    MaterialManager::renderers[5] = jvm::jnew<WaterfallMaterialRenderer>();
    MaterialManager::renderers[6] = jvm::jnew<UnlitMaterialRenderer>();
}

// client!ld.a (IIIIZI)V
void MaterialManager::setCameraTransform(jint pitch, jint renderY, jint renderZ, jint renderX, jint yaw) {
    MaterialManager::cameraRenderY = renderY;
    MaterialManager::cameraYaw = yaw;
    MaterialManager::cameraPitch = pitch;
    MaterialManager::cameraRenderX = renderX;
    MaterialManager::cameraRenderZ = renderZ;
}

// client!lm.a ()V
void MaterialManager::initNoiseTextures() {
    jvm::JArray<jbyte> texData;
    if (MaterialManager::textureBuffer == nullptr) {
        jvm::Ref<RidgedNoiseTexture> ridgedNoise = jvm::jnew<RidgedNoiseTexture>();
        texData = ridgedNoise->generateTexture();
        MaterialManager::textureBuffer = jext::java_nio_ByteBuffer::allocateDirect(texData.length());
        MaterialManager::textureBuffer->position(0);
        MaterialManager::textureBuffer->put(texData);
        MaterialManager::textureBuffer->flip();
    }
    if (MaterialManager::waterfallNoiseBuffer == nullptr) {
        jvm::Ref<FractalNoiseTexture> fractalNoise = jvm::jnew<FractalNoiseTexture>();
        texData = fractalNoise->generateTexture();
        MaterialManager::waterfallNoiseBuffer = jext::java_nio_ByteBuffer::allocateDirect(texData.length());
        MaterialManager::waterfallNoiseBuffer->position(0);
        MaterialManager::waterfallNoiseBuffer->put(texData);
        MaterialManager::waterfallNoiseBuffer->flip();
    }
}

// client!lm.b ()V
void MaterialManager::deleteNoiseTextures() {
    RT4_NOT_PORTED("MaterialManager.deleteNoiseTextures()");
    /* Java:
    {
        GL2 gl;
        int[] ids;
        if (texture3D != -1) {
            gl = GlRenderer.gl;
            ids = new int[]{texture3D};
            gl.glDeleteTextures(1, ids, 0);
            texture3D = -1;
            GlCleaner.onCardTexture -= textureBuffer.limit() * 2;
        }
        if (noise2DTextures != null) {
            gl = GlRenderer.gl;
            gl.glDeleteTextures(64, noise2DTextures, 0);
            noise2DTextures = null;
            GlCleaner.onCardTexture -= textureBuffer.limit() * 2;
        }
        if (waterfallTextureId != -1) {
            gl = GlRenderer.gl;
            ids = new int[]{waterfallTextureId};
            gl.glDeleteTextures(1, ids, 0);
            waterfallTextureId = -1;
            GlCleaner.onCardTexture -= waterfallNoiseBuffer.limit() * 2;
        }
        if (waterfallTextures != null) {
            gl = GlRenderer.gl;
            gl.glDeleteTextures(64, waterfallTextures, 0);
            waterfallTextures = null;
            GlCleaner.onCardTexture -= waterfallNoiseBuffer.limit() * 2;
        }
    }
    */
}

// client!lm.c ()V
void MaterialManager::createNoiseTextures() {
    MaterialManager::allows3DTextureMapping = GlRenderer::extTexture3dSupported;
    MaterialManager::initNoiseTextures();
    MaterialManager::uploadNoiseTexture();
    MaterialManager::uploadWaterfallNoiseTexture();
}

// client!lm.e ()V
void MaterialManager::uploadNoiseTexture() {
    RT4_NOT_PORTED("MaterialManager.uploadNoiseTexture()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        if (allows3DTextureMapping) {
            int[] texId = new int[1];
            gl.glGenTextures(1, texId, 0);
            gl.glBindTexture(GL2.GL_TEXTURE_3D, texId[0]);
            textureBuffer.position(0);
            gl.glTexImage3D(GL2.GL_TEXTURE_3D, 0, GL2.GL_LUMINANCE_ALPHA, 64, 64, 64, 0, GL2.GL_LUMINANCE_ALPHA, GL2.GL_UNSIGNED_BYTE, textureBuffer);
            gl.glTexParameteri(GL2.GL_TEXTURE_3D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_3D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
            texture3D = texId[0];
            GlCleaner.onCardTexture += textureBuffer.limit() * 2;
        } else {
            noise2DTextures = new int[64];
            gl.glGenTextures(64, noise2DTextures, 0);
            for (int i = 0; i < 64; i++) {
                GlRenderer.setTextureId(noise2DTextures[i]);
                textureBuffer.position(i * 64 * 64 * 2);
                gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_LUMINANCE_ALPHA, 64, 64, 0, GL2.GL_LUMINANCE_ALPHA, GL2.GL_UNSIGNED_BYTE, textureBuffer);
                gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
                gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
            }
            GlCleaner.onCardTexture += textureBuffer.limit() * 2;
        }
    }
    */
}

// client!lm.f ()V
void MaterialManager::uploadWaterfallNoiseTexture() {
    RT4_NOT_PORTED("MaterialManager.uploadWaterfallNoiseTexture()");
    /* Java:
    {
        GL2 gl = GlRenderer.gl;
        if (allows3DTextureMapping) {
            int[] texId = new int[1];
            gl.glGenTextures(1, texId, 0);
            gl.glBindTexture(GL2.GL_TEXTURE_3D, texId[0]);
            waterfallNoiseBuffer.position(0);
            gl.glTexImage3D(GL2.GL_TEXTURE_3D, 0, GL2.GL_LUMINANCE_ALPHA, 64, 64, 64, 0, GL2.GL_LUMINANCE_ALPHA, GL2.GL_UNSIGNED_BYTE, waterfallNoiseBuffer);
            gl.glTexParameteri(GL2.GL_TEXTURE_3D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_3D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
            waterfallTextureId = texId[0];
            GlCleaner.onCardTexture += waterfallNoiseBuffer.limit() * 2;
            return;
        }
        waterfallTextures = new int[64];
        gl.glGenTextures(64, waterfallTextures, 0);
        for (int i = 0; i < 64; i++) {
            GlRenderer.setTextureId(waterfallTextures[i]);
            waterfallNoiseBuffer.position(i * 64 * 64 * 2);
            gl.glTexImage2D(GL2.GL_TEXTURE_2D, 0, GL2.GL_LUMINANCE_ALPHA, 64, 64, 0, GL2.GL_LUMINANCE_ALPHA, GL2.GL_UNSIGNED_BYTE, waterfallNoiseBuffer);
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MIN_FILTER, GL2.GL_LINEAR);
            gl.glTexParameteri(GL2.GL_TEXTURE_2D, GL2.GL_TEXTURE_MAG_FILTER, GL2.GL_LINEAR);
        }
        GlCleaner.onCardTexture += waterfallNoiseBuffer.limit() * 2;
    }
    */
}

// client!lh.b (II)V
void MaterialManager::setUnderwaterFogRange(jint range) {
    UnderwaterMaterialRenderer::underwaterDepthRange = range;
    MaterialManager::resetArgument(3);
    MaterialManager::resetArgument(4);
}


} // namespace rt4
