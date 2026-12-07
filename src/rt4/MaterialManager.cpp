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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl;
    jvm::JArray<jint> ids;
    if (MaterialManager::texture3D != -1) {
        gl = GlRenderer::gl;
        ids = jvm::JArray<jint>{MaterialManager::texture3D};
        gl->glDeleteTextures(1, ids, 0);
        MaterialManager::texture3D = -1;
        GlCleaner::onCardTexture -= MaterialManager::textureBuffer->limit() * 2;
    }
    if (MaterialManager::noise2DTextures != nullptr) {
        gl = GlRenderer::gl;
        gl->glDeleteTextures(64, MaterialManager::noise2DTextures, 0);
        MaterialManager::noise2DTextures = nullptr;
        GlCleaner::onCardTexture -= MaterialManager::textureBuffer->limit() * 2;
    }
    if (MaterialManager::waterfallTextureId != -1) {
        gl = GlRenderer::gl;
        ids = jvm::JArray<jint>{MaterialManager::waterfallTextureId};
        gl->glDeleteTextures(1, ids, 0);
        MaterialManager::waterfallTextureId = -1;
        GlCleaner::onCardTexture -= MaterialManager::waterfallNoiseBuffer->limit() * 2;
    }
    if (MaterialManager::waterfallTextures != nullptr) {
        gl = GlRenderer::gl;
        gl->glDeleteTextures(64, MaterialManager::waterfallTextures, 0);
        MaterialManager::waterfallTextures = nullptr;
        GlCleaner::onCardTexture -= MaterialManager::waterfallNoiseBuffer->limit() * 2;
    }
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
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (MaterialManager::allows3DTextureMapping) {
        jvm::JArray<jint> texId = jvm::JArray<jint>(1);
        gl->glGenTextures(1, texId, 0);
        gl->glBindTexture(32879, texId[0]);
        MaterialManager::textureBuffer->position(0);
        gl->glTexImage3D(32879, 0, 6410, 64, 64, 64, 0, 6410, 5121, jvm::Ref<jext::java_nio_Buffer>(MaterialManager::textureBuffer));
        gl->glTexParameteri(32879, 10241, 9729);
        gl->glTexParameteri(32879, 10240, 9729);
        MaterialManager::texture3D = texId[0];
        GlCleaner::onCardTexture += MaterialManager::textureBuffer->limit() * 2;
    } else {
        MaterialManager::noise2DTextures = jvm::JArray<jint>(64);
        gl->glGenTextures(64, MaterialManager::noise2DTextures, 0);
        for (jint i = 0; i < 64; i++) {
            GlRenderer::setTextureId(MaterialManager::noise2DTextures[i]);
            MaterialManager::textureBuffer->position(i * 64 * 64 * 2);
            gl->glTexImage2D(3553, 0, 6410, 64, 64, 0, 6410, 5121, jvm::Ref<jext::java_nio_Buffer>(MaterialManager::textureBuffer));
            gl->glTexParameteri(3553, 10241, 9729);
            gl->glTexParameteri(3553, 10240, 9729);
        }
        GlCleaner::onCardTexture += MaterialManager::textureBuffer->limit() * 2;
    }
}

// client!lm.f ()V
void MaterialManager::uploadWaterfallNoiseTexture() {
    jvm::Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (MaterialManager::allows3DTextureMapping) {
        jvm::JArray<jint> texId = jvm::JArray<jint>(1);
        gl->glGenTextures(1, texId, 0);
        gl->glBindTexture(32879, texId[0]);
        MaterialManager::waterfallNoiseBuffer->position(0);
        gl->glTexImage3D(32879, 0, 6410, 64, 64, 64, 0, 6410, 5121, jvm::Ref<jext::java_nio_Buffer>(MaterialManager::waterfallNoiseBuffer));
        gl->glTexParameteri(32879, 10241, 9729);
        gl->glTexParameteri(32879, 10240, 9729);
        MaterialManager::waterfallTextureId = texId[0];
        GlCleaner::onCardTexture += MaterialManager::waterfallNoiseBuffer->limit() * 2;
        return;
    }
    MaterialManager::waterfallTextures = jvm::JArray<jint>(64);
    gl->glGenTextures(64, MaterialManager::waterfallTextures, 0);
    for (jint i = 0; i < 64; i++) {
        GlRenderer::setTextureId(MaterialManager::waterfallTextures[i]);
        MaterialManager::waterfallNoiseBuffer->position(i * 64 * 64 * 2);
        gl->glTexImage2D(3553, 0, 6410, 64, 64, 0, 6410, 5121, jvm::Ref<jext::java_nio_Buffer>(MaterialManager::waterfallNoiseBuffer));
        gl->glTexParameteri(3553, 10241, 9729);
        gl->glTexParameteri(3553, 10240, 9729);
    }
    GlCleaner::onCardTexture += MaterialManager::waterfallNoiseBuffer->limit() * 2;
}

// client!lh.b (II)V
void MaterialManager::setUnderwaterFogRange(jint range) {
    UnderwaterMaterialRenderer::underwaterDepthRange = range;
    MaterialManager::resetArgument(3);
    MaterialManager::resetArgument(4);
}


} // namespace rt4
