#include "graphics/ops/TextureOpTile.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpTile::TextureOpTile() : TextureOp(1, false) {
}

void TextureOpTile::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        horizontalTiles = buf->g1();
    } else if (opcode == 1) {
        verticalTiles = buf->g1();
    }
}

Array<int> TextureOpTile::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int tileWidth = divide(Texture::width, horizontalTiles);
        int tileHeight = divide(Texture::height, verticalTiles);
        Array<int> input;
        int i = 0;
        if (tileHeight <= 0) {
            input = getChildMonochromeOutput(0, 0);
        } else {
            i = modulo(row, tileHeight);
            input = getChildMonochromeOutput(0, divide(Texture::height * i, tileHeight));
        }
        for (i = 0; i < Texture::width; i++) {
            if (tileWidth <= 0) {
                output[i] = input[0];
            } else {
                int tileCol = modulo(i, tileWidth);
                output[i] = input[divide(Texture::width * tileCol, tileWidth)];
            }
        }
    }
    return output;
}

Array<Array<int>> TextureOpTile::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        int tileWidth = divide(Texture::width, horizontalTiles);
        int tileHeight = divide(Texture::height, verticalTiles);
        Array<Array<int>> input;
        if (tileHeight > 0) {
            int tileRow = modulo(row, tileHeight);
            input = getChildColorOutput(divide(tileRow * Texture::height, tileHeight), 0);
        } else {
            input = getChildColorOutput(0, 0);
        }
        Array<int> srcR = input[0];
        Array<int> srcB = input[2];
        Array<int> destR = output[0];
        Array<int> srcG = input[1];
        Array<int> destG = output[1];
        Array<int> destB = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int srcIdx = 0;
            if (tileWidth <= 0) {
                srcIdx = 0;
            } else {
                int tileCol = modulo(i, tileWidth);
                srcIdx = divide(tileCol * Texture::width, tileWidth);
            }
            destR[i] = srcR[srcIdx];
            destG[i] = srcG[srcIdx];
            destB[i] = srcB[srcIdx];
        }
    }
    return output;
}

} // namespace rt4
