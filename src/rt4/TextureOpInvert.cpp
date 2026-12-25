#include "rt4/TextureOpInvert.h"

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

TextureOpInvert::TextureOpInvert() : TextureOp(1, false) {
}

TextureOpInvert::~TextureOpInvert() {
}

jvm::JArray<int> TextureOpInvert::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            output[i] = 4096 - childOutput[i];
        }
    }
    return output;
}

void TextureOpInvert::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        monochrome = buffer->g1() == 1;
    }
}

jvm::JArray<jvm::JArray<int> > TextureOpInvert::getColorOutput(int row) {
    jvm::JArray<jvm::JArray<int> > output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        jvm::JArray<jvm::JArray<int> > childOutput = getChildColorOutput(row, 0);
        jvm::JArray<int> srcBlue = childOutput[2];
        jvm::JArray<int> srcRed = childOutput[0];
        jvm::JArray<int> srcGreen = childOutput[1];
        jvm::JArray<int> dstRed = output[0];
        jvm::JArray<int> dstGreen = output[1];
        jvm::JArray<int> dstBlue = output[2];
        for (int i = 0; i < Texture::width; i++) {
            dstRed[i] = 4096 - srcRed[i];
            dstGreen[i] = 4096 - srcGreen[i];
            dstBlue[i] = 4096 - srcBlue[i];
        }
    }
    return output;
}

} // namespace rt4
