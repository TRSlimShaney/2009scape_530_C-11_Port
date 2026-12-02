// rt4/Flames.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- Flames ----------------------------------------------------------------

jvm::JArray<jint> Flames::flameGradientSource;
jvm::Ref<JagString> Flames::RUNES;
jvm::JArray<jint> Flames::flameShiftX;
jint Flames::runesId;
jint Flames::flameCycle = 0;
jvm::JArray<jint> Flames::flameBuffer1;
jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > Flames::runes;
jvm::JArray<jint> Flames::flameGradient;
jvm::JArray<jint> Flames::flameBuffer2;
jvm::JArray<jint> Flames::flameIntensityBuffer;
jvm::Ref<SoftwareSprite> Flames::imageFlames;
jvm::JArray<jint> Flames::flameIntensity;
jint Flames::flameOffset = 0;
jint Flames::flameSinePhase = 0;
jint Flames::pendingSparks = 0;

Flames::Flames() {
}

Flames::~Flames() {
}

// client!gg.a (ILclient!ve;)V
void Flames::init(jvm::Ref<Js5> archive) {
    Flames::runesId = archive->getGroupId(Flames::RUNES);
}

// client!sk.a (Lclient!ve;I)Z
jboolean Flames::isReady(jvm::Ref<Js5> archive) {
    return archive->isFileReady(Flames::runesId);
}

// client!wa.a (Z)V
void Flames::update() {
    Flames::flameCycle++;
}

// client!lf.a (ILclient!ve;)V
void Flames::load(jvm::Ref<Js5> archive) {
    Flames::runes = SpriteLoader::loadSoftwareIndexedSpritesAutoDetect(Flames::runesId, archive);
    Flames::flameGradient = jvm::JArray<jint>(256);
    jint i = 0;
    for (i = 0; i < 3; i++) {
        jint nextRed = (Flames::flameGradientSource[i + 1] >> 16) & 0xFF;
        jfloat red = (jfloat)((Flames::flameGradientSource[i] >> 16) & 0xFF);
        jfloat green = (jfloat)((Flames::flameGradientSource[i] >> 8) & 0xFF);
        jfloat blue = (jfloat)(Flames::flameGradientSource[i] & 0xFF);
        jfloat redStep = ((jfloat)nextRed - red) / 64.0f;
        jint nextGreen = (Flames::flameGradientSource[i + 1] >> 8) & 0xFF;
        jfloat greenStep = ((jfloat)nextGreen - green) / 64.0f;
        jint nextBlue = Flames::flameGradientSource[i + 1] & 0xFF;
        jfloat blueStep = ((jfloat)nextBlue - blue) / 64.0f;
        for (jint j = 0; j < 64; j++) {
            Flames::flameGradient[j + i * 64] = jvm::f2i(blue) | (jvm::f2i(green) << 8) | (jvm::f2i(red) << 16);
            green += greenStep;
            blue += blueStep;
            red += redStep;
        }
    }
    for (i = 192; i < 255; i++) {
        Flames::flameGradient[i] = Flames::flameGradientSource[3];
    }
    Flames::flameBuffer1 = jvm::JArray<jint>(32768);
    Flames::flameBuffer2 = jvm::JArray<jint>(32768);
    Flames::setRune(nullptr);
    Flames::flameIntensity = jvm::JArray<jint>(32768);
    Flames::flameIntensityBuffer = jvm::JArray<jint>(32768);
    Flames::imageFlames = jvm::jnew<SoftwareSprite>(128, 254);
}

// client!vl.a (II)V
void Flames::updateFlames(jint delta) {
    if (delta > 256) {
        delta = 256;
    }
    if (delta > 10) {
        delta = 10;
    }
    Flames::flameOffset += delta * 128;
    jint i = 0;
    if (Flames::flameBuffer1.length() < Flames::flameOffset) {
        Flames::flameOffset -= Flames::flameBuffer1.length();
        i = jvm::d2i((jvm::mathRandom() * 12.0));
        Flames::setRune(Flames::runes[i]);
    }
    i = 0;
    jint decayLen = (256 - delta) * 128;
    jint decayOffset = delta * 128;
    jint row = 0;
    jint intensity = 0;
    for (row = 0; row < decayLen; row++) {
        intensity = Flames::flameIntensityBuffer[i + decayOffset] - delta * Flames::flameBuffer1[(Flames::flameBuffer1.length() - 1) & (Flames::flameOffset + i)] / 6;
        if (intensity < 0) {
            intensity = 0;
        }
        Flames::flameIntensityBuffer[i++] = intensity;
    }
    jint x = 0;
    jint rand = 0;
    for (row = 256 - delta; row < 256; row++) {
        intensity = row * 128;
        for (x = 0; x < 128; x++) {
            rand = jvm::d2i((jvm::mathRandom() * 100.0));
            if (rand < 50 && x > 10 && x < 118) {
                Flames::flameIntensityBuffer[x + intensity] = 255;
            } else {
                Flames::flameIntensityBuffer[x + intensity] = 0;
            }
        }
    }
    for (row = 0; row < 256 - delta; row++) {
        Flames::flameShiftX[row] = Flames::flameShiftX[row + delta];
    }
    for (row = 256 - delta; row < 256; row++) {
        Flames::flameShiftX[row] = jvm::d2i((std::sin((jdouble)Flames::flameSinePhase / 14.0) * 16.0 + std::sin((jdouble)Flames::flameSinePhase / 15.0) * 14.0 + std::sin((jdouble)Flames::flameSinePhase / 16.0) * 12.0));
        Flames::flameSinePhase++;
    }
    Flames::pendingSparks += delta;
    row = (delta + (client::loop & 0x1)) / 2;
    if (row <= 0) {
        return;
    }
    for (intensity = 0; intensity < Flames::pendingSparks; intensity++) {
        x = jvm::d2i((jvm::mathRandom() * 124.0)) + 2;
        rand = jvm::d2i((jvm::mathRandom() * 128.0)) + 128;
        Flames::flameIntensityBuffer[x + (rand << 7)] = 192;
    }
    Flames::pendingSparks = 0;
    jint j = 0;
    for (intensity = 0; intensity < 256; intensity++) {
        rand = intensity * 128;
        x = 0;
        for (j = -row; j < 128; j++) {
            if (row + j < 128) {
                x += Flames::flameIntensityBuffer[rand + j + row];
            }
            if (j - row - 1 >= 0) {
                x -= Flames::flameIntensityBuffer[j + rand - row - 1];
            }
            if (j >= 0) {
                Flames::flameIntensity[j + rand] = jvm::idiv(x, (row * 2 + 1));
            }
        }
    }
    for (intensity = 0; intensity < 128; intensity++) {
        x = 0;
        for (rand = -row; rand < 256; rand++) {
            j = rand * 128;
            if (rand + row < 256) {
                x += Flames::flameIntensity[row * 128 + intensity + j];
            }
            if (rand - row - 1 >= 0) {
                x -= Flames::flameIntensity[intensity + j - (row + 1) * 128];
            }
            if (rand >= 0) {
                Flames::flameIntensityBuffer[j + intensity] = jvm::idiv(x, (row * 2 + 1));
            }
        }
    }
}

// client!fh.a (BLclient!ek;)V
void Flames::setRune(jvm::Ref<SoftwareIndexedSprite> sprite) {
    jint i = 0;
    for (i = 0; i < Flames::flameBuffer1.length(); i++) {
        Flames::flameBuffer1[i] = 0;
    }
    jint offset = 0;
    for (i = 0; i < 5000; i++) {
        offset = jvm::d2i(((jdouble)256 * jvm::mathRandom() * 128.0));
        Flames::flameBuffer1[offset] = jvm::d2i((jvm::mathRandom() * 284.0));
    }
    jint x = 0;
    jint index = 0;
    for (i = 0; i < 20; i++) {
        for (offset = 1; offset < 255; offset++) {
            for (x = 1; x < 127; x++) {
                index = x + (offset << 7);
                Flames::flameBuffer2[index] = (Flames::flameBuffer1[index + 128] + Flames::flameBuffer1[index - 1] + Flames::flameBuffer1[index + 1] + Flames::flameBuffer1[index + -128]) / 4;
            }
        }
        jvm::JArray<jint> temp = Flames::flameBuffer1;
        Flames::flameBuffer1 = Flames::flameBuffer2;
        Flames::flameBuffer2 = temp;
    }
    if (sprite == nullptr) {
        return;
    }
    i = 0;
    for (offset = 0; offset < sprite->height; offset++) {
        for (x = 0; x < sprite->width; x++) {
            if (sprite->pixels[i++] != 0) {
                index = sprite->xOffset + x + 16;
                jint y = sprite->yOffset + offset + 16;
                jint idx = index + (y << 7);
                Flames::flameBuffer1[idx] = 0;
            }
        }
    }
}

// client!s.b (III)V
void Flames::render(jint x, jint y) {
    if (Flames::flameCycle > 0) {
        Flames::updateFlames(Flames::flameCycle);
        Flames::flameCycle = 0;
    }
    jint srcIndex = 0;
    jint rasterOffset = SoftwareRaster::width * y;
    jint destIndex = 0;
    for (jint row = 1; row < 255; row++) {
        jint shift = (256 - row) * Flames::flameShiftX[row] / 256;
        if (shift < 0) {
            shift = 0;
        }
        srcIndex += shift;
        jint col = 0;
        for (col = shift; col < 128; col++) {
            jint bg = SoftwareRaster::pixels[rasterOffset++ + x];
            jint intensity = Flames::flameIntensityBuffer[srcIndex++];
            if (intensity == 0) {
                Flames::imageFlames->pixels[destIndex++] = bg;
            } else {
                jint bright = intensity + 18;
                if (bright > 255) {
                    bright = 255;
                }
                jint fade = 256 - intensity - 18;
                if (fade > 255) {
                    fade = 255;
                }
                intensity = Flames::flameGradient[intensity];
                Flames::imageFlames->pixels[destIndex++] = (((fade * (bg & 0xFF00FF) + (intensity & 0xFF00FF) * bright) & -16711936) + (((intensity & 0xFF00) * bright + ((bg & 0xFF00) * fade)) & 0xFF0000)) >> 8;
            }
        }
        for (col = 0; col < shift; col++) {
            [&]() -> jint { jvm::JArray<jint> seq1 = Flames::imageFlames->pixels; jint seq2 = destIndex++; return seq1[seq2] = SoftwareRaster::pixels[x + rasterOffset++]; }();
        }
        rasterOffset += SoftwareRaster::width - 128;
    }
    if (GlRenderer::enabled) {
        GlRaster::drawPixels(Flames::imageFlames->pixels, x, y, Flames::imageFlames->width, Flames::imageFlames->height);
    } else {
        Flames::imageFlames->drawPixels(x, y);
    }
}

// static initializers, in Java's textual order
void Flames::clinit() {
    flameGradientSource = jvm::JArray<jint>{12543016, 15504954, 15914854, 16773818};
    RUNES = JagString::parse(jvm::String("runes"));
    flameShiftX = jvm::JArray<jint>(256);
}


} // namespace rt4
