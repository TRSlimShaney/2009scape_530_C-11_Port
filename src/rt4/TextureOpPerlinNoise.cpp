// rt4/TextureOpPerlinNoise.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpPerlinNoise --------------------------------------------------

// client!bi.<init> ()V
TextureOpPerlinNoise::TextureOpPerlinNoise() : TextureOp(0, true) {
    this->permutationTable = jvm::JArray<jbyte>(512);  // field initializer
}

TextureOpPerlinNoise::~TextureOpPerlinNoise() {
}

// client!bi.a (ZI[I)V
void TextureOpPerlinNoise::getNoiseRow(jint row, jvm::JArray<jint> output) {
    jint scaledY = this->frequencyY * Texture::heightFractions[row];
    jint rawX = 0;
    jint noise = 0;
    jint scale = 0;
    jshort amplitude = 0;
    jint col = 0;
    jint yPos = 0;
    jint scaledFreqX = 0;
    jint scaledFreqY = 0;
    jint smoothY = 0;
    jint cellY = 0;
    jint cellYNext = 0;
    jint permY = 0;
    jint permYNext = 0;
    if (this->octaveCount == 1) {
        amplitude = this->octaveAmplitudes[0];
        scale = this->octaveFrequencies[0] << 12;
        yPos = (scaledY * scale) >> 12;
        scaledFreqX = (this->frequencyX * scale) >> 12;
        scaledFreqY = (scale * this->frequencyY) >> 12;
        cellY = yPos >> 12;
        permY = this->permutationTable[cellY & 0xFF] & 0xFF;
        yPos &= 0xFFF;
        smoothY = MonochromeImageCache::smoothstepLookup[yPos];
        cellYNext = cellY + 1;
        if (scaledFreqY <= cellYNext) {
            cellYNext = 0;
        }
        permYNext = this->permutationTable[cellYNext & 0xFF] & 0xFF;
        if (this->normalizeOutput) {
            for (col = 0; col < Texture::width; col++) {
                rawX = this->frequencyX * Texture::widthFractions[col];
                noise = this->sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                noise = (amplitude * noise) >> 12;
                output[col] = (noise >> 1) + 2048;
            }
        } else {
            for (col = 0; col < Texture::width; col++) {
                rawX = this->frequencyX * Texture::widthFractions[col];
                noise = this->sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                output[col] = (amplitude * noise) >> 12;
            }
        }
        return;
    }
    amplitude = this->octaveAmplitudes[0];
    if ((amplitude > 8) || (amplitude < -8)) {
        scale = this->octaveFrequencies[0] << 12;
        scaledFreqY = (scale * this->frequencyY) >> 12;
        scaledFreqX = (this->frequencyX * scale) >> 12;
        yPos = (scaledY * scale) >> 12;
        cellY = yPos >> 12;
        cellYNext = cellY + 1;
        permY = this->permutationTable[cellY & 0xFF] & 0xFF;
        jint yFrac = yPos & 0xFFF;
        smoothY = MonochromeImageCache::smoothstepLookup[yFrac];
        if (cellYNext >= scaledFreqY) {
            cellYNext = 0;
        }
        permYNext = this->permutationTable[cellYNext & 0xFF] & 0xFF;
        for (col = 0; col < Texture::width; col++) {
            rawX = Texture::widthFractions[col] * this->frequencyX;
            noise = this->sampleNoise((rawX * scale) >> 12, permYNext, permY, scaledFreqX, yFrac, smoothY);
            output[col] = (noise * amplitude) >> 12;
        }
    }
    for (jint octave = 1; octave < this->octaveCount; octave++) {
        amplitude = this->octaveAmplitudes[octave];
        if ((amplitude > 8) || (amplitude < -8)) {
            scale = this->octaveFrequencies[octave] << 12;
            yPos = (scale * scaledY) >> 12;
            cellY = yPos >> 12;
            permY = this->permutationTable[cellY & 0xFF] & 0xFF;
            scaledFreqX = (this->frequencyX * scale) >> 12;
            cellYNext = cellY + 1;
            yPos &= 0xFFF;
            smoothY = MonochromeImageCache::smoothstepLookup[yPos];
            scaledFreqY = (this->frequencyY * scale) >> 12;
            if (cellYNext >= scaledFreqY) {
                cellYNext = 0;
            }
            permYNext = this->permutationTable[cellYNext & 0xFF] & 0xFF;
            if (this->normalizeOutput && octave == this->octaveCount - 1) {
                for (col = 0; col < Texture::width; col++) {
                    rawX = Texture::widthFractions[col] * this->frequencyX;
                    noise = this->sampleNoise((scale * rawX) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                    noise = ((amplitude * noise) >> 12) + output[col];
                    output[col] = (noise >> 1) + 2048;
                }
            } else {
                for (col = 0; col < Texture::width; col++) {
                    rawX = Texture::widthFractions[col] * this->frequencyX;
                    noise = this->sampleNoise((rawX * scale) >> 12, permYNext, permY, scaledFreqX, yPos, smoothY);
                    output[col] += (noise * amplitude) >> 12;
                }
            }
        }
    }
}

// client!bi.e (I)V
void TextureOpPerlinNoise::postDecode() {
    this->permutationTable = TextureOpVoronoi::getPermutationTable(this->seed);
    this->initOctaves();
    for (jint i = this->octaveCount - 1; i >= 1; i--) {
        jshort amp = this->octaveAmplitudes[i];
        if ((amp > 8) || (amp < -8)) {
            break;
        }
        this->octaveCount--;
    }
}

// client!bi.a (ILclient!wa;Z)V
void TextureOpPerlinNoise::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->normalizeOutput = buf->g1() == 1;
    } else if (opcode == 1) {
        this->octaveCount = buf->g1();
    } else if (opcode == 2) {
        this->persistence = buf->g2b();
        if (this->persistence < 0) {
            this->octaveAmplitudes = jvm::JArray<jshort>(this->octaveCount);
            for (jint i = 0; i < this->octaveCount; i++) {
                this->octaveAmplitudes[i] = (jshort)buf->g2b();
            }
        }
    } else if (opcode == 3) {
        this->frequencyX = this->frequencyY = buf->g1();
    } else if (opcode == 4) {
        this->seed = buf->g1();
    } else if (opcode == 5) {
        this->frequencyX = buf->g1();
    } else if (opcode == 6) {
        this->frequencyY = buf->g1();
    }
}

// client!bi.b (Z)V
void TextureOpPerlinNoise::initOctaves() {
    jint i = 0;
    if (this->persistence > 0) {
        this->octaveAmplitudes = jvm::JArray<jshort>(this->octaveCount);
        this->octaveFrequencies = jvm::JArray<jshort>(this->octaveCount);
        for (i = 0; i < this->octaveCount; i++) {
            this->octaveAmplitudes[i] = (jshort)jvm::d2i((std::pow((jdouble)((jfloat)this->persistence / 4096.0f), (jdouble)i) * 4096.0));
            this->octaveFrequencies[i] = (jshort)jvm::d2i(std::pow(2.0, (jdouble)i));
        }
    } else if (this->octaveAmplitudes != nullptr && this->octaveAmplitudes.length() == this->octaveCount) {
        this->octaveFrequencies = jvm::JArray<jshort>(this->octaveCount);
        for (i = 0; i < this->octaveCount; i++) {
            this->octaveFrequencies[i] = (jshort)jvm::d2i(std::pow(2.0, (jdouble)i));
        }
    }
}

// client!bi.a (IIIIIII)I
jint TextureOpPerlinNoise::sampleNoise(jint xPos, jint permYNext, jint permY, jint scaledFreqX, jint yFrac, jint smoothY) {
    jint yFracNeg = yFrac - 4096;
    jint cellX = xPos >> 12;
    jint cellXNext = cellX + 1;
    jint cellXMasked = cellX & 0xFF;
    if (cellXNext >= scaledFreqX) {
        cellXNext = 0;
    }
    jint xFrac = xPos & 0xFFF;
    jint grad = this->permutationTable[cellXMasked + permY] & 0x3;
    jint smoothX = MonochromeImageCache::smoothstepLookup[xFrac];
    jint dot0 = 0;
    if (grad > 1) {
        dot0 = grad == 2 ? xFrac - yFrac : -xFrac + -yFrac;
    } else {
        dot0 = grad == 0 ? yFrac + xFrac : -xFrac + yFrac;
    }
    cellXNext &= 0xFF;
    jint xFracNeg = xFrac - 4096;
    grad = this->permutationTable[permY + cellXNext] & 0x3;
    jint dot1 = 0;
    if (grad <= 1) {
        dot1 = grad == 0 ? yFrac + xFracNeg : -xFracNeg + yFrac;
    } else {
        dot1 = grad == 2 ? xFracNeg - yFrac : -xFracNeg + -yFrac;
    }
    grad = this->permutationTable[cellXMasked + permYNext] & 0x3;
    jint interpTop = dot0 + (((dot1 - dot0) * smoothX) >> 12);
    if (grad > 1) {
        dot0 = grad == 2 ? xFrac - yFracNeg : -xFrac - yFracNeg;
    } else {
        dot0 = grad == 0 ? xFrac + yFracNeg : yFracNeg + -xFrac;
    }
    grad = this->permutationTable[permYNext + cellXNext] & 0x3;
    if (grad > 1) {
        dot1 = grad == 2 ? xFracNeg - yFracNeg : -yFracNeg + -xFracNeg;
    } else {
        dot1 = grad == 0 ? xFracNeg + yFracNeg : yFracNeg + -xFracNeg;
    }
    jint interpBottom = dot0 + (((dot1 - dot0) * smoothX) >> 12);
    return interpTop + ((smoothY * (interpBottom - interpTop)) >> 12);
}

// client!bi.a (IB)[I
jvm::JArray<jint> TextureOpPerlinNoise::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        this->getNoiseRow(row, output);
    }
    return output;
}


} // namespace rt4
