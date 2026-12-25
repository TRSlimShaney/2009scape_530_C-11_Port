#include "rt4/TextureOpColorMultiply.h"

#include "rt4/Buffer.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

TextureOpColorMultiply::TextureOpColorMultiply() : TextureOp(1, false) {
}

TextureOpColorMultiply::~TextureOpColorMultiply() {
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

JArray<JArray<int>> TextureOpColorMultiply::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<JArray<int>> childOutput = getChildColorOutput(row, 0);
        JArray<int> srcRed = childOutput[0];
        JArray<int> srcGreen = childOutput[1];
        JArray<int> srcBlue = childOutput[2];
        JArray<int> dstGreen = output[1];
        JArray<int> dstRed = output[0];
        JArray<int> dstBlue = output[2];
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
