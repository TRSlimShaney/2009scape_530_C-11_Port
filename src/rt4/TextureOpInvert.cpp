#include "rt4/TextureOpInvert.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpInvert::TextureOpInvert() : TextureOp(1, false) {
}

TextureOpInvert::~TextureOpInvert() {
}

JArray<int> TextureOpInvert::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> childOutput = getChildMonochromeOutput(0, row);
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

JArray<JArray<int>> TextureOpInvert::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<JArray<int>> childOutput = getChildColorOutput(row, 0);
        JArray<int> srcBlue = childOutput[2];
        JArray<int> srcRed = childOutput[0];
        JArray<int> srcGreen = childOutput[1];
        JArray<int> dstRed = output[0];
        JArray<int> dstGreen = output[1];
        JArray<int> dstBlue = output[2];
        for (int i = 0; i < Texture::width; i++) {
            dstRed[i] = 4096 - srcRed[i];
            dstGreen[i] = 4096 - srcGreen[i];
            dstBlue[i] = 4096 - srcBlue[i];
        }
    }
    return output;
}

} // namespace rt4
