#include "rt4/Flames.h"

#include <cmath>

#include "rt4/GlRaster.h"
#include "rt4/GlRenderer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/client.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<int> Flames::flameGradientSource;
jvm::Ref<JagString> Flames::RUNES;
jvm::JArray<int> Flames::flameShiftX;
int Flames::runesId;
int Flames::flameCycle = 0;
jvm::JArray<int> Flames::flameBuffer1;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > Flames::runes;
jvm::JArray<int> Flames::flameGradient;
jvm::JArray<int> Flames::flameBuffer2;
jvm::JArray<int> Flames::flameIntensityBuffer;
jvm::Ref<SoftwareSprite> Flames::imageFlames;
jvm::JArray<int> Flames::flameIntensity;
int Flames::flameOffset = 0;
int Flames::flameSinePhase = 0;
int Flames::pendingSparks = 0;

Flames::Flames() {
}

Flames::~Flames() {
}

void Flames::init(jvm::Ref<Js5> archive) {
    runesId = archive->getGroupId(RUNES);
}

bool Flames::isReady(jvm::Ref<Js5> archive) {
    return archive->isFileReady(runesId);
}

void Flames::update() {
    flameCycle++;
}

void Flames::load(jvm::Ref<Js5> archive) {
    runes = SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(runesId, archive);
    flameGradient = jvm::JArray<int>(256);
    int i = 0;
    for (i = 0; i < 3; i++) {
        int nextRed = (flameGradientSource[i + 1] >> 16) & 0xFF;
        float red = (float)((flameGradientSource[i] >> 16) & 0xFF);
        float green = (float)((flameGradientSource[i] >> 8) & 0xFF);
        float blue = (float)(flameGradientSource[i] & 0xFF);
        float redStep = ((float)nextRed - red) / 64.0f;
        int nextGreen = (flameGradientSource[i + 1] >> 8) & 0xFF;
        float greenStep = ((float)nextGreen - green) / 64.0f;
        int nextBlue = flameGradientSource[i + 1] & 0xFF;
        float blueStep = ((float)nextBlue - blue) / 64.0f;
        for (int j = 0; j < 64; j++) {
            flameGradient[j + i * 64] = jvm::f2i(blue) | (jvm::f2i(green) << 8) | (jvm::f2i(red) << 16);
            green += greenStep;
            blue += blueStep;
            red += redStep;
        }
    }
    for (i = 192; i < 255; i++) {
        flameGradient[i] = flameGradientSource[3];
    }
    flameBuffer1 = jvm::JArray<int>(32768);
    flameBuffer2 = jvm::JArray<int>(32768);
    setRune(nullptr);
    flameIntensity = jvm::JArray<int>(32768);
    flameIntensityBuffer = jvm::JArray<int>(32768);
    imageFlames = jvm::jnew<SoftwareSprite>(128, 254);
}

void Flames::updateFlames(int delta) {
    if (delta > 256) {
        delta = 256;
    }
    if (delta > 10) {
        delta = 10;
    }
    flameOffset += delta * 128;
    int i = 0;
    if (flameBuffer1.length() < flameOffset) {
        flameOffset -= flameBuffer1.length();
        i = jvm::d2i((jvm::mathRandom() * 12.0));
        setRune(runes[i]);
    }
    i = 0;
    int decayLen = (256 - delta) * 128;
    int decayOffset = delta * 128;
    int row = 0;
    int intensity = 0;
    for (row = 0; row < decayLen; row++) {
        intensity = flameIntensityBuffer[i + decayOffset] - delta * flameBuffer1[(flameBuffer1.length() - 1) & (flameOffset + i)] / 6;
        if (intensity < 0) {
            intensity = 0;
        }
        flameIntensityBuffer[i++] = intensity;
    }
    int x = 0;
    int rand = 0;
    for (row = 256 - delta; row < 256; row++) {
        intensity = row * 128;
        for (x = 0; x < 128; x++) {
            rand = jvm::d2i((jvm::mathRandom() * 100.0));
            if (rand < 50 && x > 10 && x < 118) {
                flameIntensityBuffer[x + intensity] = 255;
            } else {
                flameIntensityBuffer[x + intensity] = 0;
            }
        }
    }
    for (row = 0; row < 256 - delta; row++) {
        flameShiftX[row] = flameShiftX[row + delta];
    }
    for (row = 256 - delta; row < 256; row++) {
        flameShiftX[row] = jvm::d2i((std::sin((double)flameSinePhase / 14.0) * 16.0 + std::sin((double)flameSinePhase / 15.0) * 14.0 + std::sin((double)flameSinePhase / 16.0) * 12.0));
        flameSinePhase++;
    }
    pendingSparks += delta;
    row = (delta + (client::loop & 0x1)) / 2;
    if (row <= 0) {
        return;
    }
    for (intensity = 0; intensity < pendingSparks; intensity++) {
        x = jvm::d2i((jvm::mathRandom() * 124.0)) + 2;
        rand = jvm::d2i((jvm::mathRandom() * 128.0)) + 128;
        flameIntensityBuffer[x + (rand << 7)] = 192;
    }
    pendingSparks = 0;
    int j = 0;
    for (intensity = 0; intensity < 256; intensity++) {
        rand = intensity * 128;
        x = 0;
        for (j = -row; j < 128; j++) {
            if (row + j < 128) {
                x += flameIntensityBuffer[rand + j + row];
            }
            if (j - row - 1 >= 0) {
                x -= flameIntensityBuffer[j + rand - row - 1];
            }
            if (j >= 0) {
                flameIntensity[j + rand] = jvm::idiv(x, (row * 2 + 1));
            }
        }
    }
    for (intensity = 0; intensity < 128; intensity++) {
        x = 0;
        for (rand = -row; rand < 256; rand++) {
            j = rand * 128;
            if (rand + row < 256) {
                x += flameIntensity[row * 128 + intensity + j];
            }
            if (rand - row - 1 >= 0) {
                x -= flameIntensity[intensity + j - (row + 1) * 128];
            }
            if (rand >= 0) {
                flameIntensityBuffer[j + intensity] = jvm::idiv(x, (row * 2 + 1));
            }
        }
    }
}

void Flames::setRune(jvm::Ref<SoftwareIndexedSprite> sprite) {
    int i = 0;
    for (i = 0; i < flameBuffer1.length(); i++) {
        flameBuffer1[i] = 0;
    }
    int offset = 0;
    for (i = 0; i < 5000; i++) {
        offset = jvm::d2i(((double)256 * jvm::mathRandom() * 128.0));
        flameBuffer1[offset] = jvm::d2i((jvm::mathRandom() * 284.0));
    }
    int x = 0;
    int index = 0;
    for (i = 0; i < 20; i++) {
        for (offset = 1; offset < 255; offset++) {
            for (x = 1; x < 127; x++) {
                index = x + (offset << 7);
                flameBuffer2[index] = (flameBuffer1[index + 128] + flameBuffer1[index - 1] + flameBuffer1[index + 1] + flameBuffer1[index + -128]) / 4;
            }
        }
        jvm::JArray<int> temp = flameBuffer1;
        flameBuffer1 = flameBuffer2;
        flameBuffer2 = temp;
    }
    if (sprite == nullptr) {
        return;
    }
    i = 0;
    for (offset = 0; offset < sprite->height; offset++) {
        for (x = 0; x < sprite->width; x++) {
            if (sprite->pixels[i++] != 0) {
                index = sprite->xOffset + x + 16;
                int y = sprite->yOffset + offset + 16;
                int idx = index + (y << 7);
                flameBuffer1[idx] = 0;
            }
        }
    }
}

void Flames::render(int x, int y) {
    if (flameCycle > 0) {
        updateFlames(flameCycle);
        flameCycle = 0;
    }
    int srcIndex = 0;
    int rasterOffset = SoftwareRaster::width * y;
    int destIndex = 0;
    for (int row = 1; row < 255; row++) {
        int shift = (256 - row) * flameShiftX[row] / 256;
        if (shift < 0) {
            shift = 0;
        }
        srcIndex += shift;
        int col = 0;
        for (col = shift; col < 128; col++) {
            int bg = SoftwareRaster::pixels[rasterOffset++ + x];
            int intensity = flameIntensityBuffer[srcIndex++];
            if (intensity == 0) {
                imageFlames->pixels[destIndex++] = bg;
            } else {
                int bright = intensity + 18;
                if (bright > 255) {
                    bright = 255;
                }
                int fade = 256 - intensity - 18;
                if (fade > 255) {
                    fade = 255;
                }
                intensity = flameGradient[intensity];
                imageFlames->pixels[destIndex++] = (((fade * (bg & 0xFF00FF) + (intensity & 0xFF00FF) * bright) & -16711936) + (((intensity & 0xFF00) * bright + ((bg & 0xFF00) * fade)) & 0xFF0000)) >> 8;
            }
        }
        for (col = 0; col < shift; col++) {
            [&]() -> int { jvm::JArray<int> seq1 = imageFlames->pixels; int seq2 = destIndex++; return seq1[seq2] = SoftwareRaster::pixels[x + rasterOffset++]; }();
        }
        rasterOffset += SoftwareRaster::width - 128;
    }
    if (GlRenderer::enabled) {
        GlRaster::drawPixels(imageFlames->pixels, x, y, imageFlames->width, imageFlames->height);
    } else {
        imageFlames->drawPixels(x, y);
    }
}

// static initializers, in Java's textual order
void Flames::clinit() {
    flameGradientSource = jvm::JArray<int>{12543016, 15504954, 15914854, 16773818};
    RUNES = JagString::parse(jvm::String("runes"));
    flameShiftX = jvm::JArray<int>(256);
}

} // namespace rt4
