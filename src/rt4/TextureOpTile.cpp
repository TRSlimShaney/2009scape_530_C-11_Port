// rt4/TextureOpTile.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpTile.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- TextureOpTile ---------------------------------------------------------

// client!gg.<init> ()V
TextureOpTile::TextureOpTile() : TextureOp(1, false) {
}

TextureOpTile::~TextureOpTile() {
}

// client!gg.a (ILclient!wa;Z)V
void TextureOpTile::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->horizontalTiles = buf->g1();
    } else if (opcode == 1) {
        this->verticalTiles = buf->g1();
    }
}

// client!gg.a (IB)[I
jvm::JArray<jint> TextureOpTile::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint tileWidth = jvm::idiv(Texture::width, this->horizontalTiles);
        jint tileHeight = jvm::idiv(Texture::height, this->verticalTiles);
        jvm::JArray<jint> input;
        jint i = 0;
        if (tileHeight <= 0) {
            input = this->getChildMonochromeOutput(0, 0);
        } else {
            i = jvm::irem(row, tileHeight);
            input = this->getChildMonochromeOutput(0, jvm::idiv(Texture::height * i, tileHeight));
        }
        for (i = 0; i < Texture::width; i++) {
            if (tileWidth <= 0) {
                output[i] = input[0];
            } else {
                jint tileCol = jvm::irem(i, tileWidth);
                output[i] = input[jvm::idiv(Texture::width * tileCol, tileWidth)];
            }
        }
    }
    return output;
}

// client!gg.b (II)[[I
jvm::JArray<jvm::JArray<jint> > TextureOpTile::getColorOutput(jint row) {
    jvm::JArray<jvm::JArray<jint> > output = this->colorImageCache->get(row);
    if (this->colorImageCache->invalid) {
        jint tileWidth = jvm::idiv(Texture::width, this->horizontalTiles);
        jint tileHeight = jvm::idiv(Texture::height, this->verticalTiles);
        jvm::JArray<jvm::JArray<jint> > input;
        if (tileHeight > 0) {
            jint tileRow = jvm::irem(row, tileHeight);
            input = this->getChildColorOutput(jvm::idiv(tileRow * Texture::height, tileHeight), 0);
        } else {
            input = this->getChildColorOutput(0, 0);
        }
        jvm::JArray<jint> srcR = input[0];
        jvm::JArray<jint> srcB = input[2];
        jvm::JArray<jint> destR = output[0];
        jvm::JArray<jint> srcG = input[1];
        jvm::JArray<jint> destG = output[1];
        jvm::JArray<jint> destB = output[2];
        for (jint i = 0; i < Texture::width; i++) {
            jint srcIdx = 0;
            if (tileWidth <= 0) {
                srcIdx = 0;
            } else {
                jint tileCol = jvm::irem(i, tileWidth);
                srcIdx = jvm::idiv(tileCol * Texture::width, tileWidth);
            }
            destR[i] = srcR[srcIdx];
            destG[i] = srcG[srcIdx];
            destB[i] = srcB[srcIdx];
        }
    }
    return output;
}


} // namespace rt4
