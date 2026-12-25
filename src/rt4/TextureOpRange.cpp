#include "rt4/TextureOpRange.h"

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

TextureOpRange::TextureOpRange() : TextureOp(1, false) {
}

TextureOpRange::~TextureOpRange() {
}

void TextureOpRange::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        rangeMin = buffer->g2();
    } else if (opcode == 1) {
        rangeMax = buffer->g2();
    } else if (opcode == 2) {
        monochrome = buffer->g1() == 1;
    }
}

jvm::JArray<int> TextureOpRange::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            output[i] = rangeMin + ((childOutput[i] * rangeSpan) >> 12);
        }
    }
    return output;
}

jvm::JArray<jvm::JArray<int> > TextureOpRange::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > childOutput = getChildColorOutput(row, 0);
        jvm::JArray<int> srcGreen = childOutput[1];
        jvm::JArray<int> srcBlue = childOutput[2];
        jvm::JArray<int> srcRed = childOutput[0];
        jvm::JArray<int> dstRed = output[0];
        jvm::JArray<int> dstGreen = output[1];
        jvm::JArray<int> dstBlue = output[2];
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
