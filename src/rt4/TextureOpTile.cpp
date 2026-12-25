#include "rt4/TextureOpTile.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpTile::TextureOpTile() : TextureOp(1, false) {
}

TextureOpTile::~TextureOpTile() {
}

void TextureOpTile::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        horizontalTiles = buf->g1();
    } else if (opcode == 1) {
        verticalTiles = buf->g1();
    }
}

JArray<int> TextureOpTile::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int tileWidth = jvm::idiv(Texture::width, horizontalTiles);
        int tileHeight = jvm::idiv(Texture::height, verticalTiles);
        JArray<int> input;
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

JArray<JArray<int>> TextureOpTile::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int tileWidth = jvm::idiv(Texture::width, horizontalTiles);
        int tileHeight = jvm::idiv(Texture::height, verticalTiles);
        JArray<JArray<int>> input;
        if (tileHeight > 0) {
            int tileRow = jvm::irem(row, tileHeight);
            input = getChildColorOutput(jvm::idiv(tileRow * Texture::height, tileHeight), 0);
        } else {
            input = getChildColorOutput(0, 0);
        }
        JArray<int> srcR = input[0];
        JArray<int> srcB = input[2];
        JArray<int> destR = output[0];
        JArray<int> srcG = input[1];
        JArray<int> destG = output[1];
        JArray<int> destB = output[2];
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
