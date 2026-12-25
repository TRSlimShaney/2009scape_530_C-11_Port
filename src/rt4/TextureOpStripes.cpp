#include "rt4/TextureOpStripes.h"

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

TextureOpStripes::TextureOpStripes() : TextureOp(0, true) {
}

TextureOpStripes::~TextureOpStripes() {
}

void TextureOpStripes::postDecode() {
    initStripes();
}

void TextureOpStripes::initStripes() {
    int offset = 0;
    stripeEnds = jvm::JArray<int>(stripeCount + 1);
    int stripeStep = jvm::idiv(4096, stripeCount);
    stripeStarts = jvm::JArray<int>(stripeCount + 1);
    int stripeSpan = (stripeWidth * stripeStep) >> 12;
    for (int i = 0; i < stripeCount; i++) {
        stripeStarts[i] = offset;
        stripeEnds[i] = offset + stripeSpan;
        offset += stripeStep;
    }
    stripeStarts[stripeCount] = 4096;
    stripeEnds[stripeCount] = stripeEnds[0] + 4096;
}

void TextureOpStripes::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        stripeCount = buf->g1();
    } else if (opcode == 1) {
        stripeWidth = buf->g2();
    } else if (opcode == 2) {
        direction = buf->g1();
    }
}

jvm::JArray<int> TextureOpStripes::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int y = Texture::heightFractions[row];
        int i = 0;
        if (direction == 0) {
            int16_t value = (int16_t)0;
            for (i = 0; i < stripeCount; i++) {
                if (stripeStarts[i] <= y && y < stripeStarts[i + 1]) {
                    if (y < stripeEnds[i]) {
                        value = (int16_t)4096;
                    }
                    break;
                }
            }
            ArrayUtils::fill(output, 0, Texture::width, (int)value);
        } else {
            for (int col = 0; col < Texture::width; col++) {
                int x = Texture::widthFractions[col];
                i = 0;
                int coord = direction;
                if (coord == 1) {
                    i = x;
                } else if (coord == 2) {
                    i = ((x + y - 4096) >> 1) + 2048;
                } else if (coord == 3) {
                    i = ((x - y) >> 1) + 2048;
                }
                int16_t value = (int16_t)0;
                for (coord = 0; coord < stripeCount; coord++) {
                    if (stripeStarts[coord] <= i && i < stripeStarts[coord + 1]) {
                        if (i < stripeEnds[coord]) {
                            value = (int16_t)4096;
                        }
                        break;
                    }
                }
                output[col] = (int)value;
            }
        }
    }
    return output;
}

} // namespace rt4
