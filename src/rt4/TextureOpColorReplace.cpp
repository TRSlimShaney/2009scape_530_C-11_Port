#include "rt4/TextureOpColorReplace.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpColorReplace::TextureOpColorReplace() : TextureOp(1, false) {
    targetColor = jvm::JArray<int>(3);
}

TextureOpColorReplace::~TextureOpColorReplace() {
}

void TextureOpColorReplace::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        tolerance = buf->g2();
    } else if (opcode == 1) {
        blueMultiplier = buf->g2();
    } else if (opcode == 2) {
        greenMultiplier = buf->g2();
    } else if (opcode == 3) {
        redMultiplier = buf->g2();
    } else if (opcode == 4) {
        int packed = buf->g3();
        targetColor[2] = (packed >> 12) & 0x0;
        targetColor[1] = (packed >> 4) & 0xFF0;
        targetColor[0] = (packed & 0xFF0000) << 4;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpColorReplace::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > input = getChildColorOutput(row, 0);
        jvm::JArray<int> srcR = input[0];
        jvm::JArray<int> srcG = input[1];
        jvm::JArray<int> srcB = input[2];
        jvm::JArray<int> destR = output[0];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> destB = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int r = srcR[i];
            int diff = r - targetColor[0];
            if (diff < 0) {
                diff = -diff;
            }
            if (tolerance < diff) {
                destR[i] = r;
                destG[i] = srcG[i];
                destB[i] = srcB[i];
            } else {
                int g = srcG[i];
                diff = g - targetColor[1];
                if (diff < 0) {
                    diff = -diff;
                }
                if (diff > tolerance) {
                    destR[i] = r;
                    destG[i] = g;
                    destB[i] = srcB[i];
                } else {
                    int b = srcB[i];
                    diff = b - targetColor[2];
                    if (diff < 0) {
                        diff = -diff;
                    }
                    if (diff <= tolerance) {
                        destR[i] = (redMultiplier * r) >> 12;
                        destG[i] = (greenMultiplier * g) >> 12;
                        destB[i] = (blueMultiplier * b) >> 12;
                    } else {
                        destR[i] = r;
                        destG[i] = g;
                        destB[i] = b;
                    }
                }
            }
        }
    }
    return output;
}

} // namespace rt4
