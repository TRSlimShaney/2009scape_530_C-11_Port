// rt4/TextureOpTiledSprite.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpTiledSprite.h"

#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOpSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpTiledSprite --------------------------------------------------

TextureOpTiledSprite::TextureOpTiledSprite() {
}

TextureOpTiledSprite::~TextureOpTiledSprite() {
}

// client!kd.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpTiledSprite::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid && this->loadSprite()) {
        jvm::JArray<jint> redChannel = output[0];
        jint srcRowOffset = jvm::irem(row, this->height) * this->height;
        jvm::JArray<jint> greenChannel = output[1];
        jvm::JArray<jint> blueChannel = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint pixel = this->pixels[srcRowOffset + jvm::irem(i, this->width)];
            blueChannel[i] = (pixel & 0xFF) << 4;
            greenChannel[i] = (pixel >> 4) & 0xFF0;
            redChannel[i] = (pixel >> 12) & 0xFF0;
        }
    }
    return output;
}


} // namespace rt4
