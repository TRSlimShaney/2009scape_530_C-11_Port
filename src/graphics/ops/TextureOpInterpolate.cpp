#include "graphics/ops/TextureOpInterpolate.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpInterpolate::TextureOpInterpolate() : TextureOp(3, false) {
}

Array<Array<int>> TextureOpInterpolate::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<int> mask = getChildMonochromeOutput(2, row);
        Array<Array<int>> inputA = getChildColorOutput(row, 0);
        Array<Array<int>> inputB = getChildColorOutput(row, 1);
        Array<int> destB = output[2];
        Array<int> destG = output[1];
        Array<int> srcAR = inputA[0];
        Array<int> srcAG = inputA[1];
        Array<int> destR = output[0];
        Array<int> srcBR = inputB[0];
        Array<int> srcAB = inputA[2];
        Array<int> srcBB = inputB[2];
        Array<int> srcBG = inputB[1];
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

Array<int> TextureOpInterpolate::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<int> inputA = getChildMonochromeOutput(0, row);
        Array<int> inputB = getChildMonochromeOutput(1, row);
        Array<int> mask = getChildMonochromeOutput(2, row);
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
