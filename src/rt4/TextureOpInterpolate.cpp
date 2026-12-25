#include "rt4/TextureOpInterpolate.h"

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

TextureOpInterpolate::TextureOpInterpolate() : TextureOp(3, false) {
}

TextureOpInterpolate::~TextureOpInterpolate() {
}

jvm::JArray<jvm::JArray<int> > TextureOpInterpolate::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<int> mask = getChildMonochromeOutput(2, row);
        jvm::JArray<jvm::JArray<int> > inputA = getChildColorOutput(row, 0);
        jvm::JArray<jvm::JArray<int> > inputB = getChildColorOutput(row, 1);
        jvm::JArray<int> destB = output[2];
        jvm::JArray<int> destG = output[1];
        jvm::JArray<int> srcAR = inputA[0];
        jvm::JArray<int> srcAG = inputA[1];
        jvm::JArray<int> destR = output[0];
        jvm::JArray<int> srcBR = inputB[0];
        jvm::JArray<int> srcAB = inputA[2];
        jvm::JArray<int> srcBB = inputB[2];
        jvm::JArray<int> srcBG = inputB[1];
        for (int col = 0; col < Texture::width; col++) {
            int blend = mask[col];
            if (blend == 4096) {
                destR[col] = srcAR[col];
                destG[col] = srcAG[col];
                destB[col] = srcAB[col];
            } else if (blend == 0) {
                destR[col] = srcBR[col];
                destG[col] = srcBG[col];
                destB[col] = srcBB[col];
            } else {
                int invBlend = 4096 - blend;
                destR[col] = (invBlend * srcBR[col] + blend * srcAR[col]) >> 12;
                destG[col] = (invBlend * srcBG[col] + srcAG[col] * blend) >> 12;
                destB[col] = (srcBB[col] * invBlend + srcAB[col] * blend) >> 12;
            }
        }
    }
    return output;
}

void TextureOpInterpolate::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        monochrome = buf->g1() == 1;
    }
}

jvm::JArray<int> TextureOpInterpolate::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> inputA = getChildMonochromeOutput(0, row);
        jvm::JArray<int> inputB = getChildMonochromeOutput(1, row);
        jvm::JArray<int> mask = getChildMonochromeOutput(2, row);
        for (int col = 0; col < Texture::width; col++) {
            int blend = mask[col];
            if (blend == 4096) {
                output[col] = inputA[col];
            } else if (blend == 0) {
                output[col] = inputB[col];
            } else {
                output[col] = (blend * inputA[col] + (4096 - blend) * inputB[col]) >> 12;
            }
        }
    }
    return output;
}

} // namespace rt4
