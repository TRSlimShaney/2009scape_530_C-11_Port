#include "graphics/ops/TextureOpClamp.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpClamp::TextureOpClamp() : TextureOp(1, false) {
}

void TextureOpClamp::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        lowerBound = buf->g2();
    } else if (opcode == 1) {
        upperBound = buf->g2();
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

Array<Array<int>> TextureOpClamp::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<Array<int>> input = getChildColorOutput(row, 0);
        Array<int> srcG = input[1];
        Array<int> srcB = input[2];
        Array<int> srcR = input[0];
        Array<int> destR = output[0];
        Array<int> destG = output[1];
        Array<int> destB = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int g = srcG[i];
            int r = srcR[i];
            int b = srcB[i];
            if (lowerBound > r) {
                destR[i] = lowerBound;
            } else if (r > upperBound) {
                destR[i] = upperBound;
            } else {
                destR[i] = r;
            }
            if (lowerBound > g) {
                destG[i] = lowerBound;
            } else if (g <= upperBound) {
                destG[i] = g;
            } else {
                destG[i] = upperBound;
            }
            if (b < lowerBound) {
                destB[i] = lowerBound;
            } else if (upperBound >= b) {
                destB[i] = b;
            } else {
                destB[i] = upperBound;
            }
        }
    }
    return output;
}

Array<int> TextureOpClamp::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<int> input = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            int value = input[i];
            if (lowerBound > value) {
                output[i] = lowerBound;
            } else if (upperBound >= value) {
                output[i] = value;
            } else {
                output[i] = upperBound;
            }
        }
    }
    return output;
}

} // namespace rt4
