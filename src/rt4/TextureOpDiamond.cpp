#include "rt4/TextureOpDiamond.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpDiamond::TextureOpDiamond() : TextureOp(0, true) {
}

TextureOpDiamond::~TextureOpDiamond() {
}

jvm::JArray<int> TextureOpDiamond::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int y = Texture::heightFractions[row];
        for (int col = 0; col < Texture::width; col++) {
            int x = Texture::widthFractions[col];
            int dist = 0;
            if (x > borderWidth && 4096 - borderWidth > x && 2048 - borderWidth < y && y < borderWidth + 2048) {
                dist = 2048 - x;
                dist = dist < 0 ? -dist : dist;
                dist <<= 12;
                dist = jvm::idiv(dist, 2048 - borderWidth);
                output[col] = 4096 - dist;
            } else if (x > 2048 - borderWidth && x < borderWidth + 2048) {
                dist = y - 2048;
                dist = dist >= 0 ? dist : -dist;
                dist -= borderWidth;
                dist <<= 12;
                output[col] = jvm::idiv(dist, (2048 - borderWidth));
            } else if ((y < borderWidth) || (4096 - borderWidth < y)) {
                dist = x - 2048;
                int absDist = dist < 0 ? -dist : dist;
                int borderDist = absDist - borderWidth;
                int scaled = borderDist << 12;
                output[col] = jvm::idiv(scaled, (2048 - borderWidth));
            } else if (borderWidth <= x && x <= 4096 - borderWidth) {
                output[col] = 0;
            } else {
                dist = 2048 - y;
                dist = dist < 0 ? -dist : dist;
                dist <<= 12;
                dist = jvm::idiv(dist, 2048 - borderWidth);
                output[col] = 4096 - dist;
            }
        }
    }
    return output;
}

void TextureOpDiamond::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        borderWidth = buf->g2();
    }
}

} // namespace rt4
