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

TextureOpTile::TextureOpTile() : TextureOp(1, false) {
}

TextureOpTile::~TextureOpTile() {
}

void TextureOpTile::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        horizontalTiles = buf->g1();
    } else if (opcode == 1) {
        verticalTiles = buf->g1();
    }
}

jvm::JArray<int> TextureOpTile::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int tileWidth = jvm::idiv(Texture::width, horizontalTiles);
        int tileHeight = jvm::idiv(Texture::height, verticalTiles);
        jvm::JArray<int> input;
        int i = 0;
        if (tileHeight <= 0) {
            input = getChildMonochromeOutput(0, 0);
        } else {
            i = jvm::irem(row, tileHeight);
            input = getChildMonochromeOutput(0, jvm::idiv(Texture::height * i, tileHeight));
        }
        for (i = 0; i < Texture::width; i++) {
            if (tileWidth <= 0) {
                output[i] = input[0];
            } else {
                int tileCol = jvm::irem(i, tileWidth);
                output[i] = input[jvm::idiv(Texture::width * tileCol, tileWidth)];
            }
        }
    }
    return output;
}

jvm::JArray<jvm::JArray<int> > TextureOpTile::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int tileWidth = jvm::idiv(Texture::width, horizontalTiles);
        int tileHeight = jvm::idiv(Texture::height, verticalTiles);
        jvm::JArray<jvm::JArray<int> > input;
        if (tileHeight > 0) {
            int tileRow = jvm::irem(row, tileHeight);
            input = getChildColorOutput(jvm::idiv(tileRow * Texture::height, tileHeight), 0);
        } else {
            input = getChildColorOutput(0, 0);
        }
        jvm::JArray<int> srcR = input[0];
        jvm::JArray<int> srcB = input[2];
        jvm::JArray<int> destR = output[0];
        jvm::JArray<int> srcG = input[1];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destB = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int srcIdx = 0;
            if (tileWidth <= 0) {
                srcIdx = 0;
            } else {
                int tileCol = jvm::irem(i, tileWidth);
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
