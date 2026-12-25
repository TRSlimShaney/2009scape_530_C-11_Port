#include "rt4/TextureOpPerlinNoise.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/TextureOpVoronoi.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpPerlinNoise::TextureOpPerlinNoise() : TextureOp(0, true) {
    permutationTable = jvm::JArray<int8_t>(512);
}

TextureOpPerlinNoise::~TextureOpPerlinNoise() {
}

void TextureOpPerlinNoise::getNoiseRow(int row, jvm::JArray<int> output) {
    int scaledY = frequencyY * Texture::heightFractions[row];
    int rawX = 0;
    int noise = 0;
    int scale = 0;
    int16_t amplitude = 0;
    int col = 0;
    int yPos = 0;
    int scaledFreqX = 0;
    int scaledFreqY = 0;
    int smoothY = 0;
    int cellY = 0;
    int cellYNext = 0;
    int permY = 0;
    int permYNext = 0;
    if (octaveCount == 1) {
        amplitude = octaveAmplitudes[0];
        scale = octaveFrequencies[0] << 12;
        yPos = (scaledY * scale) >> 12;
        scaledFreqX = (frequencyX * scale) >> 12;
        scaledFreqY = (scale * frequencyY) >> 12;
        cellY = yPos >> 12;
        permY = permutationTable[cellY & 0xFF] & 0xFF;
        yPos &= 0xFFF;
        smoothY = MonochromeImageCache::smoothstepLookup[yPos];
        cellYNext = cellY + 1;
        if (scaledFreqY <= cellYNext) {
            cellYNext = 0;
        }
        permYNext = permutationTable[cellYNext & 0xFF] & 0xFF;
        if (normalizeOutput) {
            for (col = 0; col < Texture::width; col++) {
                rawX = frequencyX * Texture::widthFractions[col];
                noise = sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                noise = (amplitude * noise) >> 12;
                output[col] = (noise >> 1) + 2048;
            }
        } else {
            for (col = 0; col < Texture::width; col++) {
                rawX = frequencyX * Texture::widthFractions[col];
                noise = sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                output[col] = (amplitude * noise) >> 12;
            }
        }
        return;
    }
    amplitude = octaveAmplitudes[0];
    if ((amplitude > 8) || (amplitude < -8)) {
        scale = octaveFrequencies[0] << 12;
        scaledFreqY = (scale * frequencyY) >> 12;
        scaledFreqX = (frequencyX * scale) >> 12;
        yPos = (scaledY * scale) >> 12;
        cellY = yPos >> 12;
        cellYNext = cellY + 1;
        permY = permutationTable[cellY & 0xFF] & 0xFF;
        int yFrac = yPos & 0xFFF;
        smoothY = MonochromeImageCache::smoothstepLookup[yFrac];
        if (cellYNext >= scaledFreqY) {
            cellYNext = 0;
        }
        permYNext = permutationTable[cellYNext & 0xFF] & 0xFF;
        for (col = 0; col < Texture::width; col++) {
            rawX = Texture::widthFractions[col] * frequencyX;
            noise = sampleNoise((rawX * scale) >> 12, permYNext, permY, scaledFreqX, yFrac, smoothY);
            output[col] = (noise * amplitude) >> 12;
        }
    }
    for (int octave = 1; octave < octaveCount; octave++) {
        amplitude = octaveAmplitudes[octave];
        if ((amplitude > 8) || (amplitude < -8)) {
            scale = octaveFrequencies[octave] << 12;
            yPos = (scale * scaledY) >> 12;
            cellY = yPos >> 12;
            permY = permutationTable[cellY & 0xFF] & 0xFF;
            scaledFreqX = (frequencyX * scale) >> 12;
            cellYNext = cellY + 1;
            yPos &= 0xFFF;
            smoothY = MonochromeImageCache::smoothstepLookup[yPos];
            scaledFreqY = (frequencyY * scale) >> 12;
            if (cellYNext >= scaledFreqY) {
                cellYNext = 0;
            }
            permYNext = permutationTable[cellYNext & 0xFF] & 0xFF;
            if (normalizeOutput && octave == octaveCount - 1) {
                for (col = 0; col < Texture::width; col++) {
                    rawX = Texture::widthFractions[col] * frequencyX;
                    noise = sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                    noise = ((amplitude * noise) >> 12) + output[col];
                    output[col] = (noise >> 1) + 2048;
                }
            } else {
                for (col = 0; col < Texture::width; col++) {
                    rawX = Texture::widthFractions[col] * frequencyX;
                    noise = sampleNoise((rawX * scale) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                    output[col] += (noise * amplitude) >> 12;
                }
            }
        }
    }
}

void TextureOpPerlinNoise::postDecode() {
    permutationTable = TextureOpVoronoi::getPermutationTable(seed);
    initOctaves();
    for (int i = octaveCount - 1; i >= 1; i--) {
        int16_t amp = octaveAmplitudes[i];
        if ((amp > 8) || (amp < -8)) {
            break;
        }
        octaveCount--;
    }
}

void TextureOpPerlinNoise::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        normalizeOutput = buf->g1() == 1;
    } else if (opcode == 1) {
        octaveCount = buf->g1();
    } else if (opcode == 2) {
        persistence = buf->g2b();
        if (persistence < 0) {
            octaveAmplitudes = jvm::JArray<int16_t>(octaveCount);
            for (int i = 0; i < octaveCount; i++) {
                octaveAmplitudes[i] = (int16_t)buf->g2b();
            }
        }
    } else if (opcode == 3) {
        frequencyX = frequencyY = buf->g1();
    } else if (opcode == 4) {
        seed = buf->g1();
    } else if (opcode == 5) {
        frequencyX = buf->g1();
    } else if (opcode == 6) {
        frequencyY = buf->g1();
    }
}

void TextureOpPerlinNoise::initOctaves() {
    int i = 0;
    if (persistence > 0) {
        octaveAmplitudes = jvm::JArray<int16_t>(octaveCount);
        octaveFrequencies = jvm::JArray<int16_t>(octaveCount);
        for (i = 0; i < octaveCount; i++) {
            octaveAmplitudes[i] = (int16_t)jvm::d2i((std::pow((double)((float)persistence / 4096.0f), (double)i) * 4096.0));
            octaveFrequencies[i] = (int16_t)jvm::d2i(std::pow(2.0, (double)i));
        }
    } else if (octaveAmplitudes != nullptr && octaveAmplitudes.length() == octaveCount) {
        octaveFrequencies = jvm::JArray<int16_t>(octaveCount);
        for (i = 0; i < octaveCount; i++) {
            octaveFrequencies[i] = (int16_t)jvm::d2i(std::pow(2.0, (double)i));
        }
    }
}

int TextureOpPerlinNoise::sampleNoise(int xPos, int permYNext, int permY, int scaledFreqX, int yFrac, int smoothY) {
    int yFracNeg = yFrac - 4096;
    int cellX = xPos >> 12;
    int cellXNext = cellX + 1;
    int cellXMasked = cellX & 0xFF;
    if (cellXNext >= scaledFreqX) {
        cellXNext = 0;
    }
    int xFrac = xPos & 0xFFF;
    int grad = permutationTable[cellXMasked + permY] & 0x3;
    int smoothX = MonochromeImageCache::smoothstepLookup[xFrac];
    int dot0 = 0;
    if (grad > 1) {
        dot0 = grad == 2 ? xFrac - yFrac : -xFrac + -yFrac;
    } else {
        dot0 = grad == 0 ? yFrac + xFrac : -xFrac + yFrac;
    }
    cellXNext &= 0xFF;
    int xFracNeg = xFrac - 4096;
    grad = permutationTable[permY + cellXNext] & 0x3;
    int dot1 = 0;
    if (grad <= 1) {
        dot1 = grad == 0 ? yFrac + xFracNeg : -xFracNeg + yFrac;
    } else {
        dot1 = grad == 2 ? xFracNeg - yFrac : -xFracNeg + -yFrac;
    }
    grad = permutationTable[cellXMasked + permYNext] & 0x3;
    int interpTop = dot0 + (((dot1 - dot0) * smoothX) >> 12);
    if (grad > 1) {
        dot0 = grad == 2 ? xFrac - yFracNeg : -xFrac - yFracNeg;
    } else {
        dot0 = grad == 0 ? xFrac + yFracNeg : yFracNeg + -xFrac;
    }
    grad = permutationTable[permYNext + cellXNext] & 0x3;
    if (grad > 1) {
        dot1 = grad == 2 ? xFracNeg - yFracNeg : -yFracNeg + -xFracNeg;
    } else {
        dot1 = grad == 0 ? xFracNeg + yFracNeg : yFracNeg + -xFracNeg;
    }
    int interpBottom = dot0 + (((dot1 - dot0) * smoothX) >> 12);
    return interpTop + ((smoothY * (interpBottom - interpTop)) >> 12);
}

jvm::JArray<int> TextureOpPerlinNoise::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        getNoiseRow(row, output);
    }
    return output;
}

} // namespace rt4
