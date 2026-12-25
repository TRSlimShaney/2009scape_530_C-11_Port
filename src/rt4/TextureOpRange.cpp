#include "rt4/TextureOpRange.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpRange::TextureOpRange() : TextureOp(1, false) {
}

TextureOpRange::~TextureOpRange() {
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

JArray<int> TextureOpRange::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            output[i] = rangeMin + ((childOutput[i] * rangeSpan) >> 12);
        }
    }
    return output;
}

JArray<JArray<int>> TextureOpRange::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<JArray<int>> childOutput = getChildColorOutput(row, 0);
        JArray<int> srcGreen = childOutput[1];
        JArray<int> srcBlue = childOutput[2];
        JArray<int> srcRed = childOutput[0];
        JArray<int> dstRed = output[0];
        JArray<int> dstGreen = output[1];
        JArray<int> dstBlue = output[2];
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
