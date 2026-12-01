// rt4/TextureOpTexture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpTexture.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpTexture ------------------------------------------------------

// client!ui.<init> ()V
TextureOpTexture::TextureOpTexture() : TextureOp(0, false) {
}

TextureOpTexture::~TextureOpTexture() {
}

// client!ui.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpTexture::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid && this->loadTexture()) {
        jint srcRowOffset = (this->height == Texture::height ? row : jvm::idiv(this->height * row, Texture::height)) * this->width;
        jvm::JArray<jint> redChannel = output[0];
        jvm::JArray<jint> greenChannel = output[1];
        jvm::JArray<jint> blueChannel = output[2];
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

// client!ui.a (Z)Z
jboolean TextureOpTexture::loadTexture() {
    if (this->pixels != nullptr) {
        return true;
    } else if (this->textureId < 0) {
        return false;
    } else {
        jint prevWidth = Texture::width;
        jint prevHeight = Texture::height;
        jint size = Texture::provider->isLowDetail(this->textureId) ? 64 : 128;
        this->pixels = Texture::provider->getPixels(this->textureId);
        this->height = size;
        this->width = size;
        Texture::setSize(prevHeight, prevWidth);
        return this->pixels != nullptr;
    }
}

// client!ui.a (ILclient!wa;Z)V
void TextureOpTexture::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        this->textureId = buffer->g2();
    }
}

// client!ui.e (B)V
void TextureOpTexture::clearImageCache() {
    TextureOp::clearImageCache();
    this->pixels = nullptr;
}

// client!ui.d (B)I
jint TextureOpTexture::getRequiredTextureId() {
    return this->textureId;
}


} // namespace rt4
