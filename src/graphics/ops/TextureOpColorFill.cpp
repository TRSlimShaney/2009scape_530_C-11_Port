#include "graphics/ops/TextureOpColorFill.h"

#include "core/Buffer.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpColorFill::TextureOpColorFill(int color) : TextureOp(0, false) {
    setColor(color);
}

TextureOpColorFill::TextureOpColorFill() : TextureOpColorFill(0) {
}

void TextureOpColorFill::setColor(int color) {
    green = (color >> 4) & 0xFF0;
    blue = (color & 0xFF) << 4;
    red = (color >> 12) & 0xFF0;
}

Array<Array<int>> TextureOpColorFill::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<int> redChannel = output[0];
        Array<int> greenChannel = output[1];
        Array<int> blueChannel = output[2];
        for (int i = 0; i < Texture::width; i++) {
            redChannel[i] = red;
            greenChannel[i] = green;
            blueChannel[i] = blue;
        }
    }
    return output;
}

void TextureOpColorFill::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        setColor(buffer->g3());
    }
}

} // namespace rt4
