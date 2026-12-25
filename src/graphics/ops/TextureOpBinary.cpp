#include "graphics/ops/TextureOpBinary.h"

#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpBinary::TextureOpBinary() : TextureOp(1, true) {
}

JArray<int> TextureOpBinary::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        JArray<int> childOutput = getChildMonochromeOutput(0, row);
        for (int i = 0; i < Texture::width; i++) {
            int value = childOutput[i];
            output[i] = minValue <= value && value <= maxValue ? 4096 : 0;
        }
    }
    return output;
}

void TextureOpBinary::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        minValue = buffer->g2();
    } else if (opcode == 1) {
        maxValue = buffer->g2();
    }
}

} // namespace rt4
