// rt4/TextureOpSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpSprite.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpSprite -------------------------------------------------------

// client!nh.<init> ()V
TextureOpSprite::TextureOpSprite() : TextureOp(0, false) {
}

TextureOpSprite::~TextureOpSprite() {
}

// client!nh.h (I)Z
jboolean TextureOpSprite::loadSprite() {
    if (this->pixels != nullptr) {
        return true;
    } else if (this->spriteId < 0) {
        return false;
    } else {
        jvm::Ref<SoftwareSprite> sprite = Texture::spriteGroupId < 0 ? SpriteLoader::loadSoftwareSpriteAutoDetect(Texture::spritesArchive, this->spriteId) : SpriteLoader::loadSoftwareSprite(this->spriteId, Texture::spritesArchive, Texture::spriteGroupId);
        sprite->trim();
        this->height = sprite->height;
        this->width = sprite->width;
        this->pixels = sprite->pixels;
        return true;
    }
}

// client!nh.f (I)I
jint TextureOpSprite::getRequiredSpriteId() {
    return this->spriteId;
}

// client!nh.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpSprite::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid && this->loadSprite()) {
        jvm::JArray<jint> redChannel = output[0];
        jvm::JArray<jint> greenChannel = output[1];
        jvm::JArray<jint> blueChannel = output[2];
        jint srcRowOffset = (this->height == Texture::height ? row : jvm::idiv(this->height * row, Texture::height)) * this->width;
        jint i = 0;
        jint pixel = 0;
        if (Texture::width == this->width) {
            for (i = 0; i < Texture::width; i++) {
                pixel = this->pixels[srcRowOffset++];
                blueChannel[i] = (pixel & 0xFF) << 4;
                greenChannel[i] = (pixel >> 4) & 0xFF0;
                redChannel[i] = (pixel >> 12) & 0xFF0;
            }
        } else {
            for (i = 0; i < Texture::width; i++) {
                pixel = jvm::idiv(this->width * i, Texture::width);
                jint color = this->pixels[srcRowOffset + pixel];
                blueChannel[i] = (color & 0xFF) << 4;
                greenChannel[i] = (color >> 4) & 0xFF0;
                redChannel[i] = (color >> 12) & 0xFF0;
            }
        }
    }
    return output;
}

// client!nh.a (ILclient!wa;Z)V
void TextureOpSprite::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->spriteId = buffer->g2();
    }
}

// client!nh.e (B)V
void TextureOpSprite::clearImageCache() {
    TextureOp::clearImageCache();
    this->pixels = nullptr;
}


} // namespace rt4
