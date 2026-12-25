#include "rt4/Js5GlTextureProvider.h"

#include "rt4/Buffer.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSolidColorTexture.h"
#include "rt4/GlTexture.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/MaterialManager.h"
#include "rt4/Node.h"
#include "rt4/SecondaryNode.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

Js5GlTextureProvider::Js5GlTextureProvider(jvm::Ref<Js5> textureDefs, jvm::Ref<Js5> textureConfig, jvm::Ref<Js5> sprites, int capacity, bool lowDetail) {
    this->sprites = sprites;
    this->lowDetail = lowDetail;
    this->capacity = capacity;
    this->textureDefs = textureDefs;
    glTextures = jvm::jnew<LruHashTable>(this->capacity);
    if (GlRenderer::enabled) {
        solidColorSprites = jvm::jnew<LruHashTable>(this->capacity);
    } else {
        solidColorSprites = nullptr;
    }
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(textureConfig->fetchFile(0, 0));
    int textureCount = buffer->g2();
    animationTypes = jvm::JArray<int8_t>(textureCount);
    brightnessValues = jvm::JArray<int8_t>(textureCount);
    scrollSpeeds = jvm::JArray<int8_t>(textureCount);
    averageColors = jvm::JArray<int16_t>(textureCount);
    materialTypes = jvm::JArray<int8_t>(textureCount);
    opaque = jvm::JArray<bool>(textureCount);
    forceLowDetail = jvm::JArray<bool>(textureCount);
    repeating = jvm::JArray<bool>(textureCount);
    defined = jvm::JArray<bool>(textureCount);
    flipped = jvm::JArray<bool>(textureCount);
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

Js5GlTextureProvider::~Js5GlTextureProvider() {
}

void Js5GlTextureProvider::resetAnimatedTextures(int deltaTime) {
    for (jvm::Ref<GlTexture> texture = jvm::jcast<GlTexture>(glTextures->head()); texture != nullptr; texture = jvm::jcast<GlTexture>(glTextures->next())) {
        if (texture->animationDirty) {
            texture->scrollAnimation(deltaTime);
            texture->animationDirty = false;
        }
    }
}

jvm::JArray<int> Js5GlTextureProvider::getPixels(int textureId) {
    jvm::Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    return texture == nullptr ? jvm::JArray<int>() : texture->getPixels(lowDetail || forceLowDetail[textureId], jvm::Ref<TextureProvider>(this), sprites);
}

void Js5GlTextureProvider::bindTexture(int textureId) {
    MaterialManager::setMaterial(animationTypes[textureId] & 0xFF, materialTypes[textureId] & 0xFF);
    bool bound = false;
    jvm::Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    if (texture != nullptr) {
        bound = texture->bind(sprites, jvm::Ref<TextureProvider>(this), lowDetail || forceLowDetail[textureId]);
    }
    if (!bound) {
        jvm::Ref<GlSolidColorTexture> fallback = getOrCreateSolidColorTexture(textureId);
        fallback->bind();
    }
}

jvm::Ref<GlTexture> Js5GlTextureProvider::getOrLoadGlTexture(int textureId) {
    jvm::Ref<GlTexture> texture = jvm::jcast<GlTexture>(glTextures->get((int64_t)textureId));
    if (texture != nullptr) {
        return texture;
    }
    jvm::JArray<int8_t> data = textureDefs->fetchFile(textureId, 0);
    if (data == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
        texture = jvm::jnew<GlTexture>(buffer);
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

jvm::Ref<GlSolidColorTexture> Js5GlTextureProvider::getOrCreateSolidColorTexture(int textureId) {
    jvm::Ref<GlSolidColorTexture> texture = jvm::jcast<GlSolidColorTexture>(solidColorSprites->get((int64_t)textureId));
    if (texture == nullptr) {
        texture = jvm::jnew<GlSolidColorTexture>(averageColors[textureId] & 0xFFFF);
        solidColorSprites->put(texture, (int64_t)textureId);
        return texture;
    } else {
        return texture;
    }
}

bool Js5GlTextureProvider::isTextureLoaded(int textureId) {
    jvm::Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    return texture != nullptr && texture->isReady(jvm::Ref<TextureProvider>(this), sprites);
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
    glTextures = jvm::jnew<LruHashTable>(this->capacity);
    if (GlRenderer::enabled) {
        solidColorSprites = jvm::jnew<LruHashTable>(this->capacity);
    } else {
        solidColorSprites = nullptr;
    }
}

bool Js5GlTextureProvider::isTextureRepeating(int textureId) {
    return repeating[textureId];
}

jvm::JArray<int> Js5GlTextureProvider::getAnimatedPixels(int textureId, float animationProgress) {
    jvm::Ref<GlTexture> texture = getOrLoadGlTexture(textureId);
    if (texture == nullptr) {
        return nullptr;
    } else {
        texture->animationDirty = true;
        return texture->getAnimatedPixels(jvm::Ref<TextureProvider>(this), animationProgress, sprites, lowDetail || forceLowDetail[textureId]);
    }
}

} // namespace rt4
