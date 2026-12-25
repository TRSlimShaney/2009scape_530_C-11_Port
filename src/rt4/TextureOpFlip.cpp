#include "rt4/TextureOpFlip.h"

#include "rt4/ArrayUtils.h"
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

TextureOpFlip::TextureOpFlip() : TextureOp(1, false) {
}

TextureOpFlip::~TextureOpFlip() {
}

void TextureOpFlip::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        flipHorizontal = buf->g1() == 1;
    } else if (opcode == 1) {
        flipVertical = buf->g1() == 1;
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpFlip::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > srcColor = getChildColorOutput(flipVertical ? Texture::heightMask - row : row, 0);
        jvm::JArray<int> srcR = srcColor[0];
        jvm::JArray<int> srcB = srcColor[2];
        jvm::JArray<int> srcG = srcColor[1];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destB = output[2];
        jvm::JArray<int> destR = output[0];
        int col = 0;
        if (flipHorizontal) {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[Texture::widthMask - col];
                destG[col] = srcG[Texture::widthMask - col];
                destB[col] = srcB[Texture::widthMask - col];
            }
        } else {
            for (col = 0; col < Texture::width; col++) {
                destR[col] = srcR[col];
                destG[col] = srcG[col];
                destB[col] = srcB[col];
            }
        }
    }
    return output;
}

jvm::JArray<int> TextureOpFlip::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> srcRow = getChildMonochromeOutput(0, flipVertical ? Texture::heightMask - row : row);
        if (flipHorizontal) {
            for (int col = 0; col < Texture::width; col++) {
                output[col] = srcRow[Texture::widthMask - col];
            }
        } else {
            ArrayUtils::copy(srcRow, 0, output, 0, Texture::width);
        }
    }
    return output;
}

} // namespace rt4
