#include "graphics/Js5GlTextureProvider.h"

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/Node.h"
#include "core/SecondaryNode.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSolidColorTexture.h"
#include "graphics/GlTexture.h"
#include "graphics/MaterialManager.h"
#include "graphics/TextureProvider.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Js5GlTextureProvider::Js5GlTextureProvider(Ref<Js5> textureDefs, Ref<Js5> textureConfig, Ref<Js5> sprites, int capacity, bool lowDetail) {
    this->sprites = sprites;
    this->lowDetail = lowDetail;
    this->capacity = capacity;
    this->textureDefs = textureDefs;
    glTextures = makeRef<LruHashTable<GlTexture>>(this->capacity);
    if (GlRenderer::enabled) {
        solidColorSprites = makeRef<LruHashTable<GlSolidColorTexture>>(this->capacity);
    } else {
        solidColorSprites = nullptr;
    }
    Ref<Buffer> buffer = makeRef<Buffer>(textureConfig->fetchFile(0, 0));
    int textureCount = buffer->g2();
    animationTypes = Array<int8_t>(textureCount);
    brightnessValues = Array<int8_t>(textureCount);
    scrollSpeeds = Array<int8_t>(textureCount);
    averageColors = Array<int16_t>(textureCount);
    materialTypes = Array<int8_t>(textureCount);
    opaque = Array<bool>(textureCount);
    forceLowDetail = Array<bool>(textureCount);
    repeating = Array<bool>(textureCount);
    defined = Array<bool>(textureCount);
    flipped = Array<bool>(textureCount);
    int i = 0;
    for (i = 0; i < textureCount; i++) {
        defined[i] = buffer->g1() == 1;
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            repeating[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            opaque[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            forceLowDetail[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            flipped[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            scrollSpeeds[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            brightnessValues[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            materialTypes[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            animationTypes[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (defined[i]) {
            averageColors[i] = (int16_t)buffer->g2();
        }
    }
}

Js5GlTextureProvider::~Js5GlTextureProvider() = default;

void Js5GlTextureProvider::resetAnimatedTextures(int deltaTime) {
    for (Ref<GlTexture> texture = glTextures->head(); texture != nullptr; texture = glTextures->next()) {
        if (texture->animationDirty) {
            texture->scrollAnimation(deltaTime);
            texture->animationDirty = false;
        }
    }
}

Array<int> Js5GlTextureProvider::getPixels(int textureId) {
    Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    return texture == nullptr ? Array<int>() : texture->getPixels(lowDetail || forceLowDetail[textureId], Ref<TextureProvider>(this), sprites);
}

void Js5GlTextureProvider::bindTexture(int textureId) {
    MaterialManager::setMaterial(animationTypes[textureId] & 0xFF, materialTypes[textureId] & 0xFF);
    bool bound = false;
    Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    if (texture != nullptr) {
        bound = texture->bind(sprites, Ref<TextureProvider>(this), lowDetail || forceLowDetail[textureId]);
    }
    if (!bound) {
        Ref<GlSolidColorTexture> fallback = getOrCreateSolidColorTexture(textureId);
        fallback->bind();
    }
}

Ref<GlTexture> Js5GlTextureProvider::getOrLoadGlTexture(int textureId) {
    Ref<GlTexture> texture = glTextures->get((int64_t)textureId);
    if (texture != nullptr) {
        return texture;
    }
    Array<int8_t> data = textureDefs->fetchFile(textureId, 0);
    if (data == nullptr) {
        return nullptr;
    } else {
        Ref<Buffer> buffer = makeRef<Buffer>(data);
        texture = makeRef<GlTexture>(buffer);
        glTextures->put(texture, (int64_t)textureId);
        return texture;
    }
}

int Js5GlTextureProvider::getAnimationType(int textureId) {
    return animationTypes[textureId] & 0xFF;
}

int Js5GlTextureProvider::getMaterialType(int textureId) {
    return materialTypes[textureId] & 0xFF;
}

int Js5GlTextureProvider::getTextureSpeed(int textureId) {
    return scrollSpeeds[textureId] & 0xFF;
}

bool Js5GlTextureProvider::isOpaque(int textureId) {
    return opaque[textureId];
}

Ref<GlSolidColorTexture> Js5GlTextureProvider::getOrCreateSolidColorTexture(int textureId) {
    Ref<GlSolidColorTexture> texture = solidColorSprites->get((int64_t)textureId);
    if (texture == nullptr) {
        texture = makeRef<GlSolidColorTexture>(averageColors[textureId] & 0xFFFF);
        solidColorSprites->put(texture, (int64_t)textureId);
        return texture;
    } else {
        return texture;
    }
}

bool Js5GlTextureProvider::isTextureLoaded(int textureId) {
    Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    return texture != nullptr && texture->isReady(Ref<TextureProvider>(this), sprites);
}

void Js5GlTextureProvider::setLowDetail(bool lowDetail) {
    this->lowDetail = lowDetail;
    clear();
}

bool Js5GlTextureProvider::isTextureFlipped(int textureId) {
    return flipped[textureId];
}

int Js5GlTextureProvider::getTextureBrightness(int textureId) {
    return brightnessValues[textureId] & 0xFF;
}

void Js5GlTextureProvider::clear() {
    glTextures->clear();
    if (solidColorSprites != nullptr) {
        solidColorSprites->clear();
    }
}

int Js5GlTextureProvider::getAverageColor(int textureId) {
    return averageColors[textureId] & 0xFFFF;
}

bool Js5GlTextureProvider::isLowDetail(int textureId) {
    return lowDetail || forceLowDetail[textureId];
}

void Js5GlTextureProvider::setCapacity(int capacity) {
    this->capacity = capacity;
    glTextures = makeRef<LruHashTable<GlTexture>>(this->capacity);
    if (GlRenderer::enabled) {
        solidColorSprites = makeRef<LruHashTable<GlSolidColorTexture>>(this->capacity);
    } else {
        solidColorSprites = nullptr;
    }
}

bool Js5GlTextureProvider::isTextureRepeating(int textureId) {
    return repeating[textureId];
}

Array<int> Js5GlTextureProvider::getAnimatedPixels(int textureId, float animationProgress) {
    Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    if (texture == nullptr) {
        return nullptr;
    } else {
        texture->animationDirty = true;
        return texture->getAnimatedPixels(Ref<TextureProvider>(this), animationProgress, sprites, lowDetail || forceLowDetail[textureId]);
    }
}

} // namespace rt4
