#include "rt4/TextureOpBinary.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpBinary::TextureOpBinary() : TextureOp(1, true) {
}

TextureOpBinary::~TextureOpBinary() {
}

jvm::JArray<int> TextureOpBinary::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        jvm::JArray<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            int value = childOutput[i];
            output[i] = minValue <= value && value <= maxValue ? 4096 : 0;
        }
    }
    return output;
}

void TextureOpBinary::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        minValue = buffer->g2();
    } else if (opcode == 1) {
        maxValue = buffer->g2();
    }
}

} // namespace rt4
