#include "graphics/ops/TextureOpRange.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpRange::TextureOpRange() : TextureOp(1, false) {
}

void TextureOpRange::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        rangeMin = buffer->g2();
    } else if (opcode == 1) {
        rangeMax = buffer->g2();
    } else if (opcode == 2) {
        monochrome = buffer->g1() == 1;
    }
}

Array<int> TextureOpRange::getMonochromeOutput(int row) {
    Array<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        Array<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            output[i] = rangeMin + ((childOutput[i] * rangeSpan) >> 12);
        }
    }
    return output;
}

Array<Array<int>> TextureOpRange::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<Array<int>> childOutput = getChildColorOutput(row, 0);
        Array<int> srcGreen = childOutput[1];
        Array<int> srcBlue = childOutput[2];
        Array<int> srcRed = childOutput[0];
        Array<int> dstRed = output[0];
        Array<int> dstGreen = output[1];
        Array<int> dstBlue = output[2];
        for (int i = 0; i < Texture::width; i++) {
            dstRed[i] = rangeMin + ((rangeSpan * srcRed[i]) >> 12);
            dstGreen[i] = ((rangeSpan * srcGreen[i]) >> 12) + rangeMin;
            dstBlue[i] = rangeMin + ((rangeSpan * srcBlue[i]) >> 12);
        }
    }
    return output;
}

void TextureOpRange::postDecode() {
    rangeSpan = rangeMax - rangeMin;
}

} // namespace rt4
