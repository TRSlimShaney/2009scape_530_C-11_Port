#include "rt4/TextureOpWaveform.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpWaveform::TextureOpWaveform() : TextureOp(0, true) {
}

TextureOpWaveform::~TextureOpWaveform() {
}

jvm::JArray<int> TextureOpWaveform::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int rowFraction = Texture::heightFractions[row];
        int halfRow = (rowFraction - 2048) >> 1;
        for (int i = 0; i < Texture::width; i++) {
            int colFraction = Texture::widthFractions[i];
            int halfCol = (colFraction - 2048) >> 1;
            int value = 0;
            if (shape == 0) {
                value = (colFraction - rowFraction) * frequency;
            } else {
                int distSq = (halfCol * halfCol + halfRow * halfRow) >> 12;
                value = jvm::d2i((std::sqrt((double)((float)distSq / 4096.0f)) * 4096.0));
                value = jvm::d2i(((double)(value * frequency) * 3.141592653589793));
            }
            value -= value & -4096;
            if (waveform == 0) {
                value = (TextureOp::SINE[(value >> 4) & 0xFF] + 4096) >> 1;
            } else if (waveform == 2) {
                value -= 2048;
                if (value < 0) {
                    value = -value;
                }
                value = (2048 - value) << 1;
            }
            output[i] = value;
        }
    }
    return output;
}

void TextureOpWaveform::postDecode() {
    TextureOp::createTrigonometryTables();
}

void TextureOpWaveform::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        shape = buffer->g1();
    } else if (opcode == 1) {
        waveform = buffer->g1();
    } else if (opcode == 3) {
        frequency = buffer->g1();
    }
}

} // namespace rt4
