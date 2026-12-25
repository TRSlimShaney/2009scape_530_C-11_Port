#include "graphics/ops/TextureOpColorMultiply.h"

#include "core/Buffer.h"
#include "graphics/MonochromeImageCache.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/Texture.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

TextureOpColorMultiply::TextureOpColorMultiply() : TextureOp(1, false) {
}

void TextureOpColorMultiply::decode(int opcode, Ref<Buffer> buffer) {
    if (opcode == 0) {
        redMultiplier = buffer->g2();
    } else if (opcode == 1) {
        greenMultiplier = buffer->g2();
    } else if (opcode == 2) {
        blueMultiplier = buffer->g2();
    }
}

Array<Array<int>> TextureOpColorMultiply::getColorOutput(int row) {
    Array<Array<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        Array<Array<int>> childOutput = getChildColorOutput(row, 0);
        Array<int> srcRed = childOutput[0];
        Array<int> srcGreen = childOutput[1];
        Array<int> srcBlue = childOutput[2];
        Array<int> dstGreen = output[1];
        Array<int> dstRed = output[0];
        Array<int> dstBlue = output[2];
        for (int i = 0; i < Texture::width; i++) {
            int red = srcRed[i];
            int green = srcGreen[i];
            int blue = srcBlue[i];
            if (red == blue && green == blue) {
                dstRed[i] = (redMultiplier * red) >> 12;
                dstGreen[i] = (blue * greenMultiplier) >> 12;
                dstBlue[i] = (green * blueMultiplier) >> 12;
            } else {
                dstRed[i] = redMultiplier;
                dstGreen[i] = greenMultiplier;
                dstBlue[i] = blueMultiplier;
            }
        }
    }
    return output;
}

} // namespace rt4
