#include "rt4/TextureOpWaveInterference.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpWaveInterference::TextureOpWaveInterference() : TextureOp(0, true) {
}

TextureOpWaveInterference::~TextureOpWaveInterference() {
}

void TextureOpWaveInterference::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        offsetX1 = buf->g2();
    } else if (opcode == 1) {
        offsetY1 = buf->g2();
    } else if (opcode == 2) {
        offsetX2 = buf->g2();
    } else if (opcode == 3) {
        offsetY2 = buf->g2();
    } else if (opcode == 4) {
        waveFrequency = buf->g2();
    } else if (opcode == 5) {
        waveAmplitude = buf->g2();
    } else if (opcode == 6) {
        waveDivisor = buf->g2();
    }
}

jvm::JArray<int> TextureOpWaveInterference::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int y = Texture::heightFractions[row] - 2048;
        for (int col = 0; col < Texture::width; col++) {
            int y1 = y + offsetY1;
            int x = Texture::widthFractions[col] - 2048;
            int x1 = offsetX1 + x;
            int y1w = y1 < -2048 ? y1 + 4096 : y1;
            int y1c = y1w > 2048 ? y1w - 4096 : y1w;
            int x2 = x + offsetX2;
            int x1w = x1 < -2048 ? x1 + 4096 : x1;
            int x1c = x1w <= 2048 ? x1w : x1w - 4096;
            int x2w = x2 >= -2048 ? x2 : x2 + 4096;
            int x2c = x2w > 2048 ? x2w - 4096 : x2w;
            int y2 = y + offsetY2;
            int y2w = y2 < -2048 ? y2 + 4096 : y2;
            int y2c = y2w > 2048 ? y2w - 4096 : y2w;
            output[col] = isInsidePrimaryWave(x1c, y1c) || isInsideSecondaryWave(x2c, y2c) ? 4096 : 0;
        }
    }
    return output;
}

bool TextureOpWaveInterference::isInsideSecondaryWave(int x, int y) {
    int phase = (waveFrequency * (x + y)) >> 12;
    int cosVal = TextureOp::COSINE[((phase * 255) >> 12) & 0xFF];
    int scaled = jvm::idiv((cosVal << 12), waveFrequency);
    int divided = jvm::idiv((scaled << 12), waveDivisor);
    int bound = (divided * waveAmplitude) >> 12;
    return bound > y - x && -bound < y - x;
}

void TextureOpWaveInterference::postDecode() {
    TextureOp::createTrigonometryTables();
}

bool TextureOpWaveInterference::isInsidePrimaryWave(int x, int y) {
    int phase = ((y - x) * waveFrequency) >> 12;
    int cosVal = TextureOp::COSINE[((phase * 255) >> 12) & 0xFF];
    int scaled = jvm::idiv((cosVal << 12), waveFrequency);
    int divided = jvm::idiv((scaled << 12), waveDivisor);
    int bound = (divided * waveAmplitude) >> 12;
    return y + x < bound && -bound < y + x;
}

} // namespace rt4
