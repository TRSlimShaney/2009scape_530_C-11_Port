#include "graphics/MaterialManager.h"

#include "config/Preferences.h"
#include "graphics/GlCleaner.h"
#include "graphics/GlRenderer.h"
#include "graphics/LiquidMaterialRenderer.h"
#include "graphics/MaterialRenderer.h"
#include "graphics/NoiseVolumes.h"
#include "graphics/SpecularMaterialRenderer.h"
#include "graphics/UnderwaterMaterialRenderer.h"
#include "graphics/UnlitMaterialRenderer.h"
#include "graphics/WaterfallMaterialRenderer.h"
#include "graphics/WaterMaterialRenderer.h"
#include "platform/OpenGL.h"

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

namespace {

// Kept: they take a while to make.
Array<int8_t> s_ridges, s_streaks;

const int SIZE = NoiseVolumes::SIZE;

// One texture with depth, or else one for each picture.
void uploadNoise(const Array<int8_t>& noise, int& volume, Array<int>& pictures) {
    if (MaterialManager::allows3DTextureMapping) {
        volume = platform::OpenGl::newTexture();
        glBindTexture(GL_TEXTURE_3D, volume);
        glTexImage3D(GL_TEXTURE_3D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data());
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    } else {
        pictures = Array<int>(SIZE);
        for (int i = 0; i < SIZE; i++) {
            pictures[i] = platform::OpenGl::newTexture();
            GlRenderer::setTextureId(pictures[i]);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_LUMINANCE_ALPHA, SIZE, SIZE, 0, GL_LUMINANCE_ALPHA, GL_UNSIGNED_BYTE, noise.data() + i * SIZE * SIZE * 2);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        }
    }
    GlCleaner::onCardTexture += noise.length() * 2;
}

void deleteNoise(const Array<int8_t>& noise, int& volume, Array<int>& pictures) {
    if (volume == -1 && pictures == nullptr) return;
    if (volume != -1) platform::OpenGl::deleteTexture(volume);
    if (pictures != nullptr)
        for (int picture : pictures) platform::OpenGl::deleteTexture(picture);
    volume = -1;
    pictures = nullptr;
    GlCleaner::onCardTexture -= noise.length() * 2;
}

} // namespace

void MaterialManager::initNoiseTextures() {
    if (s_ridges == nullptr) s_ridges = NoiseVolumes::makeRidges();
    if (s_streaks == nullptr) s_streaks = NoiseVolumes::makeStreaks();
}

void MaterialManager::deleteNoiseTextures() {
    deleteNoise(s_ridges, texture3D, noise2DTextures);
    deleteNoise(s_streaks, waterfallTextureId, waterfallTextures);
}

void MaterialManager::createNoiseTextures() {
    allows3DTextureMapping = GlRenderer::extTexture3dSupported;
    initNoiseTextures();
    uploadNoise(s_ridges, texture3D, noise2DTextures);
    uploadNoise(s_streaks, waterfallTextureId, waterfallTextures);
}

void MaterialManager::setUnderwaterFogRange(int range) {
    UnderwaterMaterialRenderer::underwaterDepthRange = range;
    resetArgument(3);
    resetArgument(4);
}

} // namespace rt4
