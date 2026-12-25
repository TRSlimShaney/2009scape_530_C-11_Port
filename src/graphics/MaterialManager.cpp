#include "graphics/MaterialManager.h"

#include "config/Preferences.h"
#include "graphics/FractalNoiseTexture.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/LiquidMaterialRenderer.h"
#include "graphics/MaterialRenderer.h"
#include "graphics/RidgedNoiseTexture.h"
#include "graphics/SpecularMaterialRenderer.h"
#include "graphics/UnderwaterMaterialRenderer.h"
#include "graphics/UnlitMaterialRenderer.h"
#include "graphics/WaterfallMaterialRenderer.h"
#include "graphics/WaterMaterialRenderer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

constexpr int MaterialManager::WATER;
int MaterialManager::currentType = 0;
bool MaterialManager::renderingUnderwater = false;
Array<Ref<MaterialRenderer>> MaterialManager::renderers;
int MaterialManager::currentArg = 0;
int MaterialManager::cameraRenderY;
int MaterialManager::cameraYaw;
int MaterialManager::cameraPitch;
int MaterialManager::cameraRenderX;
int MaterialManager::cameraRenderZ;
bool MaterialManager::allows3DTextureMapping;
Array<int> MaterialManager::waterfallTextures;
Array<int> MaterialManager::noise2DTextures;
int MaterialManager::texture3D = -1;
int MaterialManager::waterfallTextureId = -1;
Ref<jext::java_nio_ByteBuffer> MaterialManager::waterfallNoiseBuffer;
Ref<jext::java_nio_ByteBuffer> MaterialManager::textureBuffer;

void MaterialManager::setMaterial(int arg, int type) {
    if (type == 4 && !Preferences::highWaterDetail) {
        type = 2;
        arg = 2;
    }
    if (currentType != type) {
        if (renderingUnderwater) {
            return;
        }
        if (currentType != 0) {
            renderers[currentType]->unbind();
        }
        if (type != 0) {
            Ref<MaterialRenderer> renderer = renderers[type];
            renderer->bind();
            renderer->setArgument(arg);
        }
        currentType = type;
        currentArg = arg;
    } else if (type != 0 && arg != currentArg) {
        renderers[type]->setArgument(arg);
        currentArg = arg;
    }
}

void MaterialManager::resetArgument(int type) {
    if (type == currentType) {
        Ref<MaterialRenderer> renderer = renderers[type];
        renderer->setArgument(currentArg);
    }
}

int MaterialManager::getFlags() {
    return currentType == 0 ? 0 : renderers[currentType]->getFlags();
}

void MaterialManager::quit() {
    renderers = nullptr;
    deleteNoiseTextures();
}

void MaterialManager::init() {
    createNoiseTextures();
    renderers = Array<Ref<MaterialRenderer>>(7);
    renderers[1] = makeRef<SpecularMaterialRenderer>();
    renderers[2] = makeRef<LiquidMaterialRenderer>();
    renderers[3] = makeRef<UnderwaterMaterialRenderer>();
    renderers[4] = makeRef<WaterMaterialRenderer>();
    renderers[5] = makeRef<WaterfallMaterialRenderer>();
    renderers[6] = makeRef<UnlitMaterialRenderer>();
}

void MaterialManager::setCameraTransform(int pitch, int renderY, int renderZ, int renderX, int yaw) {
    cameraRenderY = renderY;
    cameraYaw = yaw;
    cameraPitch = pitch;
    cameraRenderX = renderX;
    cameraRenderZ = renderZ;
}

void MaterialManager::initNoiseTextures() {
    Array<int8_t> texData;
    if (textureBuffer == nullptr) {
        Ref<RidgedNoiseTexture> ridgedNoise = makeRef<RidgedNoiseTexture>();
        texData = ridgedNoise->generateTexture();
        textureBuffer = jext::java_nio_ByteBuffer::allocateDirect(texData.length());
        textureBuffer->position(0);
        textureBuffer->put(texData);
        textureBuffer->flip();
    }
    if (waterfallNoiseBuffer == nullptr) {
        Ref<FractalNoiseTexture> fractalNoise = makeRef<FractalNoiseTexture>();
        texData = fractalNoise->generateTexture();
        waterfallNoiseBuffer = jext::java_nio_ByteBuffer::allocateDirect(texData.length());
        waterfallNoiseBuffer->position(0);
        waterfallNoiseBuffer->put(texData);
        waterfallNoiseBuffer->flip();
    }
}

void MaterialManager::deleteNoiseTextures() {
    Ref<jext::com_jogamp_opengl_GL2> gl;
    Array<int> ids;
    if (texture3D != -1) {
        gl = GlRenderer::gl;
        ids = Array<int>{texture3D};
        gl->glDeleteTextures(1, ids, 0);
        texture3D = -1;
        GlCleaner::onCardTexture -= textureBuffer->limit() * 2;
    }
    if (noise2DTextures != nullptr) {
        gl = GlRenderer::gl;
        gl->glDeleteTextures(64, noise2DTextures, 0);
        noise2DTextures = nullptr;
        GlCleaner::onCardTexture -= textureBuffer->limit() * 2;
    }
    if (waterfallTextureId != -1) {
        gl = GlRenderer::gl;
        ids = Array<int>{waterfallTextureId};
        gl->glDeleteTextures(1, ids, 0);
        waterfallTextureId = -1;
        GlCleaner::onCardTexture -= waterfallNoiseBuffer->limit() * 2;
    }
    if (waterfallTextures != nullptr) {
        gl = GlRenderer::gl;
        gl->glDeleteTextures(64, waterfallTextures, 0);
        waterfallTextures = nullptr;
        GlCleaner::onCardTexture -= waterfallNoiseBuffer->limit() * 2;
    }
}

void MaterialManager::createNoiseTextures() {
    allows3DTextureMapping = GlRenderer::extTexture3dSupported;
    initNoiseTextures();
    uploadNoiseTexture();
    uploadWaterfallNoiseTexture();
}

void MaterialManager::uploadNoiseTexture() {
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (allows3DTextureMapping) {
        Array<int> texId = Array<int>(1);
        gl->glGenTextures(1, texId, 0);
        gl->glBindTexture(32879, texId[0]);
        textureBuffer->position(0);
        gl->glTexImage3D(32879, 0, 6410, 64, 64, 64, 0, 6410, 5121, Ref<jext::java_nio_Buffer>(textureBuffer));
        gl->glTexParameteri(32879, 10241, 9729);
        gl->glTexParameteri(32879, 10240, 9729);
        texture3D = texId[0];
        GlCleaner::onCardTexture += textureBuffer->limit() * 2;
    } else {
        noise2DTextures = Array<int>(64);
        gl->glGenTextures(64, noise2DTextures, 0);
        for (int i = 0; i < 64; i++) {
            GlRenderer::setTextureId(noise2DTextures[i]);
            textureBuffer->position(i * 64 * 64 * 2);
            gl->glTexImage2D(3553, 0, 6410, 64, 64, 0, 6410, 5121, Ref<jext::java_nio_Buffer>(textureBuffer));
            gl->glTexParameteri(3553, 10241, 9729);
            gl->glTexParameteri(3553, 10240, 9729);
        }
        GlCleaner::onCardTexture += textureBuffer->limit() * 2;
    }
}

void MaterialManager::uploadWaterfallNoiseTexture() {
    Ref<jext::com_jogamp_opengl_GL2> gl = GlRenderer::gl;
    if (allows3DTextureMapping) {
        Array<int> texId = Array<int>(1);
        gl->glGenTextures(1, texId, 0);
        gl->glBindTexture(32879, texId[0]);
        waterfallNoiseBuffer->position(0);
        gl->glTexImage3D(32879, 0, 6410, 64, 64, 64, 0, 6410, 5121, Ref<jext::java_nio_Buffer>(waterfallNoiseBuffer));
        gl->glTexParameteri(32879, 10241, 9729);
        gl->glTexParameteri(32879, 10240, 9729);
        waterfallTextureId = texId[0];
        GlCleaner::onCardTexture += waterfallNoiseBuffer->limit() * 2;
        return;
    }
    waterfallTextures = Array<int>(64);
    gl->glGenTextures(64, waterfallTextures, 0);
    for (int i = 0; i < 64; i++) {
        GlRenderer::setTextureId(waterfallTextures[i]);
        waterfallNoiseBuffer->position(i * 64 * 64 * 2);
        gl->glTexImage2D(3553, 0, 6410, 64, 64, 0, 6410, 5121, Ref<jext::java_nio_Buffer>(waterfallNoiseBuffer));
        gl->glTexParameteri(3553, 10241, 9729);
        gl->glTexParameteri(3553, 10240, 9729);
    }
    GlCleaner::onCardTexture += waterfallNoiseBuffer->limit() * 2;
}

void MaterialManager::setUnderwaterFogRange(int range) {
    UnderwaterMaterialRenderer::underwaterDepthRange = range;
    resetArgument(3);
    resetArgument(4);
}

} // namespace rt4
