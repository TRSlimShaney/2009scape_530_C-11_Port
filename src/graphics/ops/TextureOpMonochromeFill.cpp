#include "graphics/ops/TextureOpMonochromeFill.h"

#include "core/ArrayUtils.h"
#include "core/Buffer.h"
#include "graphics/ColorImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpMonochromeFill::TextureOpMonochromeFill(int value) : TextureOp(0, true) {
    fillValue = 4096;
    fillValue = value;
}

TextureOpMonochromeFill::TextureOpMonochromeFill() : TextureOpMonochromeFill(4096) {
}

void TextureOpMonochromeFill::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        fillValue = (buffer->g1() << 12) / 255;
    }
}

JArray<int> TextureOpMonochromeFill::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        ArrayUtils::fill(output, 0, Texture::width, fillValue);
    }
    return output;
}

} // namespace rt4
