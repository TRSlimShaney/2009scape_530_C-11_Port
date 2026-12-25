#include "rt4/TextureOpClamp.h"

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

TextureOpClamp::TextureOpClamp() : TextureOp(1, false) {
}

TextureOpClamp::~TextureOpClamp() {
}

void TextureOpClamp::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        lowerBound = buf->g2();
    } else if (opcode == 1) {
        upperBound = buf->g2();
    } else if (opcode == 2) {
        monochrome = buf->g1() == 1;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpClamp::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > input = getChildColorOutput(row, 0);
        jvm::JArray<int> srcG = input[1];
        jvm::JArray<int> srcB = input[2];
        jvm::JArray<int> srcR = input[0];
        jvm::JArray<int> destR = output[0];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destB = output[2];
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

jvm::JArray<int> TextureOpClamp::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> input = getChildMonochromeOutput(0, row);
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
