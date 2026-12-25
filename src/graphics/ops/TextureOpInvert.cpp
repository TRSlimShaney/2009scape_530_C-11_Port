#include "graphics/ops/TextureOpInvert.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpInvert::TextureOpInvert() : TextureOp(1, false) {
}

Array<int> TextureOpInvert::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            output[i] = 4096 - childOutput[i];
        }
    }
    return output;
}

void TextureOpInvert::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        monochrome = buffer->g1() == 1;
    }
}

Array<Array<int>> TextureOpInvert::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<Array<int>> childOutput = getChildColorOutput(row, 0);
        Array<int> srcBlue = childOutput[2];
        Array<int> srcRed = childOutput[0];
        Array<int> srcGreen = childOutput[1];
        Array<int> dstRed = output[0];
        Array<int> dstGreen = output[1];
        Array<int> dstBlue = output[2];
        for (int i = 0; i < Texture::width; i++) {
            dstRed[i] = 4096 - srcRed[i];
            dstGreen[i] = 4096 - srcGreen[i];
            dstBlue[i] = 4096 - srcBlue[i];
        }
    }
    return output;
}

} // namespace rt4
