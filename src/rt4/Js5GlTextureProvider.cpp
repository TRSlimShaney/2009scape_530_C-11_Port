// rt4/Js5GlTextureProvider.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Js5GlTextureProvider --------------------------------------------------

// client!nk.<init> (Lclient!ve;Lclient!ve;Lclient!ve;IZ)V
Js5GlTextureProvider::Js5GlTextureProvider(jvm::Ref<Js5> textureDefs, jvm::Ref<Js5> textureConfig, jvm::Ref<Js5> sprites, jint capacity, jboolean lowDetail) {
    this->sprites = sprites;
    this->lowDetail = lowDetail;
    this->capacity = capacity;
    this->textureDefs = textureDefs;
    this->glTextures = jvm::jnew<LruHashTable>(this->capacity);
    if (GlRenderer::enabled) {
        this->solidColorSprites = jvm::jnew<LruHashTable>(this->capacity);
    } else {
        this->solidColorSprites = nullptr;
    }
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(textureConfig->fetchFile(0, 0));
    jint textureCount = buffer->g2();
    this->animationTypes = jvm::JArray<jbyte>(textureCount);
    this->brightnessValues = jvm::JArray<jbyte>(textureCount);
    this->scrollSpeeds = jvm::JArray<jbyte>(textureCount);
    this->averageColors = jvm::JArray<jshort>(textureCount);
    this->materialTypes = jvm::JArray<jbyte>(textureCount);
    this->opaque = jvm::JArray<jboolean>(textureCount);
    this->forceLowDetail = jvm::JArray<jboolean>(textureCount);
    this->repeating = jvm::JArray<jboolean>(textureCount);
    this->defined = jvm::JArray<jboolean>(textureCount);
    this->flipped = jvm::JArray<jboolean>(textureCount);
    jint i = 0;
    for (i = 0; i < textureCount; i++) {
        this->defined[i] = buffer->g1() == 1;
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->repeating[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->opaque[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->forceLowDetail[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->flipped[i] = buffer->g1() == 1;
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->scrollSpeeds[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->brightnessValues[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->materialTypes[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->animationTypes[i] = buffer->g1b();
        }
    }
    for (i = 0; i < textureCount; i++) {
        if (this->defined[i]) {
            this->averageColors[i] = (jshort)buffer->g2();
        }
    }
}

Js5GlTextureProvider::~Js5GlTextureProvider() {
}

// client!nk.a (ZI)V
void Js5GlTextureProvider::resetAnimatedTextures(jint deltaTime) {
    for (jvm::Ref<GlTexture> texture = jvm::jcast<GlTexture>(this->glTextures->head()); texture != nullptr; texture = jvm::jcast<GlTexture>(this->glTextures->next())) {
        if (texture->animationDirty) {
            texture->scrollAnimation(deltaTime);
            texture->animationDirty = false;
        }
    }
}

// client!nk.e (II)[I
jvm::JArray<jint> Js5GlTextureProvider::getPixels(jint textureId) {
    jvm::Ref<GlTexture> texture = this->getOrLoadGlTexture(textureId);
    return texture == nullptr ? jvm::JArray<jint>() : texture->getPixels(this->lowDetail || this->forceLowDetail[textureId], jvm::Ref<TextureProvider>(this), this->sprites);
}

// client!nk.a (IZ)V
void Js5GlTextureProvider::bindTexture(jint textureId) {
    MaterialManager::setMaterial(this->animationTypes[textureId] & 0xFF, this->materialTypes[textureId] & 0xFF);
    jboolean bound = false;
    jvm::Ref<GlTexture> texture = this->getOrLoadGlTexture(textureId);
    if (texture != nullptr) {
        bound = texture->bind(this->sprites, jvm::Ref<TextureProvider>(this), this->lowDetail || this->forceLowDetail[textureId]);
    }
    if (!bound) {
        jvm::Ref<GlSolidColorTexture> fallback = this->getOrCreateSolidColorTexture(textureId);
        fallback->bind();
    }
}

// client!nk.i (II)Lclient!uh;
jvm::Ref<GlTexture> Js5GlTextureProvider::getOrLoadGlTexture(jint textureId) {
    jvm::Ref<GlTexture> texture = jvm::jcast<GlTexture>(this->glTextures->get((jlong)textureId));
    if (texture != nullptr) {
        return texture;
    }
    jvm::JArray<jbyte> data = this->textureDefs->fetchFile(textureId, 0);
    if (data == nullptr) {
        return nullptr;
    } else {
        jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
        texture = jvm::jnew<GlTexture>(buffer);
        this->glTextures->put(texture, (jlong)textureId);
        return texture;
    }
}

// client!nk.b (IZ)I
jint Js5GlTextureProvider::getAnimationType(jint textureId) {
    return this->animationTypes[textureId] & 0xFF;
}

// client!nk.g (II)I
jint Js5GlTextureProvider::getMaterialType(jint textureId) {
    return this->materialTypes[textureId] & 0xFF;
}

// client!nk.a (II)I
jint Js5GlTextureProvider::getTextureSpeed(jint textureId) {
    return this->scrollSpeeds[textureId] & 0xFF;
}

// client!nk.a (BI)Z
jboolean Js5GlTextureProvider::isOpaque(jint textureId) {
    return this->opaque[textureId];
}

// client!nk.j (II)Lclient!sd;
jvm::Ref<GlSolidColorTexture> Js5GlTextureProvider::getOrCreateSolidColorTexture(jint textureId) {
    jvm::Ref<GlSolidColorTexture> texture = jvm::jcast<GlSolidColorTexture>(this->solidColorSprites->get((jlong)textureId));
    if (texture == nullptr) {
        texture = jvm::jnew<GlSolidColorTexture>(this->averageColors[textureId] & 0xFFFF);
        this->solidColorSprites->put(texture, (jlong)textureId);
        return texture;
    } else {
        return texture;
    }
}

// client!nk.b (II)Z
jboolean Js5GlTextureProvider::isTextureLoaded(jint textureId) {
    jvm::Ref<GlTexture> texture = this->getOrLoadGlTexture(textureId);
    return texture != nullptr && texture->isReady(jvm::Ref<TextureProvider>(this), this->sprites);
}

// client!nk.b (ZI)V
void Js5GlTextureProvider::setLowDetail(jboolean lowDetail) {
    this->lowDetail = lowDetail;
    this->clear();
}

// client!nk.c (II)Z
jboolean Js5GlTextureProvider::isTextureFlipped(jint textureId) {
    return this->flipped[textureId];
}

// client!nk.h (II)I
jint Js5GlTextureProvider::getTextureBrightness(jint textureId) {
    return this->brightnessValues[textureId] & 0xFF;
}

// client!nk.b (I)V
void Js5GlTextureProvider::clear() {
    this->glTextures->clear();
    if (this->solidColorSprites != nullptr) {
        this->solidColorSprites->clear();
    }
}

// client!nk.d (II)I
jint Js5GlTextureProvider::getAverageColor(jint textureId) {
    return this->averageColors[textureId] & 0xFFFF;
}

// client!nk.b (BI)Z
jboolean Js5GlTextureProvider::isLowDetail(jint textureId) {
    return this->lowDetail || this->forceLowDetail[textureId];
}

// client!nk.k (II)V
void Js5GlTextureProvider::setCapacity(jint capacity) {
    this->capacity = capacity;
    this->glTextures = jvm::jnew<LruHashTable>(this->capacity);
    if (GlRenderer::enabled) {
        this->solidColorSprites = jvm::jnew<LruHashTable>(this->capacity);
    } else {
        this->solidColorSprites = nullptr;
    }
}

// client!nk.f (II)Z
jboolean Js5GlTextureProvider::isTextureRepeating(jint textureId) {
    return this->repeating[textureId];
}

// client!nk.a (IZF)[I
jvm::JArray<jint> Js5GlTextureProvider::getAnimatedPixels(jint textureId, jfloat animationProgress) {
    jvm::Ref<GlTexture> texture = this->getOrLoadGlTexture(textureId);
    if (texture == nullptr) {
        return nullptr;
    } else {
        texture->animationDirty = true;
        return texture->getAnimatedPixels(jvm::Ref<TextureProvider>(this), animationProgress, this->sprites, this->lowDetail || this->forceLowDetail[textureId]);
    }
}


} // namespace rt4
