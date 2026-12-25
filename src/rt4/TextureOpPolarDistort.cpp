#include "rt4/TextureOpPolarDistort.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpPolarDistort::TextureOpPolarDistort() : TextureOp(3, false) {
}

TextureOpPolarDistort::~TextureOpPolarDistort() {
}

JArray<JArray<int>> TextureOpPolarDistort::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<int> angleInput = getChildMonochromeOutput(1, row);
        JArray<int> radiusInput = getChildMonochromeOutput(2, row);
        JArray<int> destB = output[2];
        JArray<int> destG = output[1];
        JArray<int> destR = output[0];
        for (int col = 0; col < Texture::width; col++) {
            int angle = ((angleInput[col] * 255) >> 12) & 0xFF;
            int radius = (radiusInput[col] * amplitude) >> 12;
            int dx = (radius * TextureOp::COSINE[angle]) >> 12;
            int dy = (TextureOp::SINE[angle] * radius) >> 12;
            int srcX = ((dx >> 12) + col) & Texture::widthMask;
            int srcY = Texture::heightMask & (row + (dy >> 12));
            JArray<JArray<int>> srcColor = getChildColorOutput(srcY, 0);
            destR[col] = srcColor[0][srcX];
            destG[col] = srcColor[1][srcX];
            destB[col] = srcColor[2][srcX];
        }
    }
    return output;
}

JArray<int> TextureOpPolarDistort::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> angleInput = getChildMonochromeOutput(1, row);
        JArray<int> radiusInput = getChildMonochromeOutput(2, row);
        for (int col = 0; col < Texture::width; col++) {
            int radius = (amplitude * radiusInput[col]) >> 12;
            int angle = (angleInput[col] >> 4) & 0xFF;
            int dx = (TextureOp::COSINE[angle] * radius) >> 12;
            int dy = (TextureOp::SINE[angle] * radius) >> 12;
            int srcX = Texture::widthMask & ((dx >> 12) + col);
            int srcY = Texture::heightMask & ((dy >> 12) + row);
            JArray<int> srcRow = getChildMonochromeOutput(0, srcY);
            output[col] = srcRow[srcX];
        }
    }
    return output;
}

void TextureOpPolarDistort::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        amplitude = buf->g2() << 4;
    } else if (opcode == 1) {
        monochrome = buf->g1() == 1;
    }
}

void TextureOpPolarDistort::postDecode() {
    TextureOp::createTrigonometryTables();
}

} // namespace rt4
