#include "rt4/TextureOpMonochromeFill.h"

#include "rt4/ArrayUtils.h"
#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpMonochromeFill::TextureOpMonochromeFill(int value) : TextureOp(0, true) {
    fillValue = 4096;
    fillValue = value;
}

TextureOpMonochromeFill::TextureOpMonochromeFill() : TextureOpMonochromeFill(4096) {
}

TextureOpMonochromeFill::~TextureOpMonochromeFill() {
}

void TextureOpMonochromeFill::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        fillValue = (buffer->g1() << 12) / 255;
    }
}

jvm::JArray<int> TextureOpMonochromeFill::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        ArrayUtils::fill(output, 0, Texture::width, fillValue);
    }
    return output;
}

} // namespace rt4
