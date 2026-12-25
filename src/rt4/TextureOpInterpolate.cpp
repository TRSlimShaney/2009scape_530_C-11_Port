#include "rt4/TextureOpInterpolate.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpInterpolate::TextureOpInterpolate() : TextureOp(3, false) {
}

TextureOpInterpolate::~TextureOpInterpolate() {
}

JArray<JArray<int>> TextureOpInterpolate::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<int> mask = getChildMonochromeOutput(2, row);
        JArray<JArray<int>> inputA = getChildColorOutput(row, 0);
        JArray<JArray<int>> inputB = getChildColorOutput(row, 1);
        JArray<int> destB = output[2];
        JArray<int> destG = output[1];
        JArray<int> srcAR = inputA[0];
        JArray<int> srcAG = inputA[1];
        JArray<int> destR = output[0];
        JArray<int> srcBR = inputB[0];
        JArray<int> srcAB = inputA[2];
        JArray<int> srcBB = inputB[2];
        JArray<int> srcBG = inputB[1];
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

void TextureOpInterpolate::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        monochrome = buf->g1() == 1;
    }
}

JArray<int> TextureOpInterpolate::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> inputA = getChildMonochromeOutput(0, row);
        JArray<int> inputB = getChildMonochromeOutput(1, row);
        JArray<int> mask = getChildMonochromeOutput(2, row);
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
