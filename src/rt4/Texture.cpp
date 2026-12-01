// rt4/Texture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Texture.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/TextureOp.h"
#include "rt4/TextureOpBarkPattern.h"
#include "rt4/TextureOpBinary.h"
#include "rt4/TextureOpBoxBlur.h"
#include "rt4/TextureOpBrickwork.h"
#include "rt4/TextureOpBumpMap.h"
#include "rt4/TextureOpClamp.h"
#include "rt4/TextureOpColorFill.h"
#include "rt4/TextureOpColorGradient.h"
#include "rt4/TextureOpColorMultiply.h"
#include "rt4/TextureOpColorReplace.h"
#include "rt4/TextureOpCombine.h"
#include "rt4/TextureOpCurve.h"
#include "rt4/TextureOpDiamond.h"
#include "rt4/TextureOpEmboss.h"
#include "rt4/TextureOpFlip.h"
#include "rt4/TextureOpHorizontalGradient.h"
#include "rt4/TextureOpHslAdjust.h"
#include "rt4/TextureOpInterpolate.h"
#include "rt4/TextureOpInvert.h"
#include "rt4/TextureOpKaleidoscope.h"
#include "rt4/TextureOpLineScatter.h"
#include "rt4/TextureOpMandelbrot.h"
#include "rt4/TextureOpMonochrome.h"
#include "rt4/TextureOpMonochromeFill.h"
#include "rt4/TextureOpNoise.h"
#include "rt4/TextureOpNormalMap.h"
#include "rt4/TextureOpPerlinNoise.h"
#include "rt4/TextureOpPolarDistort.h"
#include "rt4/TextureOpRange.h"
#include "rt4/TextureOpShapeRasterizer.h"
#include "rt4/TextureOpSprite.h"
#include "rt4/TextureOpSquareGrid.h"
#include "rt4/TextureOpStripes.h"
#include "rt4/TextureOpTexture.h"
#include "rt4/TextureOpTile.h"
#include "rt4/TextureOpTiledSprite.h"
#include "rt4/TextureOpVerticalGradient.h"
#include "rt4/TextureOpVoronoi.h"
#include "rt4/TextureOpWaveInterference.h"
#include "rt4/TextureOpWaveform.h"
#include "rt4/TextureProvider.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Texture ---------------------------------------------------------------

jvm::JArray<jint> Texture::brightnessMap;
constexpr jint Texture::spriteGroupId;
jdouble Texture::brightness = -1.0;
jvm::Ref<TextureProvider> Texture::provider;
jint Texture::width;
jvm::Ref<Js5> Texture::spritesArchive;
jint Texture::height;
jvm::JArray<jint> Texture::widthFractions;
jint Texture::heightMask;
jint Texture::widthMask;
jint Texture::widthScale;
jvm::JArray<jint> Texture::heightFractions;

// client!lc.<init> (Lclient!wa;)V
Texture::Texture(jvm::Ref<Buffer> buf) {
    jint opCount = buf->g1();
    this->operations = jvm::JArray<jvm::Ref<TextureOp> >(opCount);
    jvm::JArray<jvm::JArray<jint> > inputIndices = jvm::JArray<jvm::JArray<jint> >(opCount);
    jint textureCount = 0;
    jint spriteCount = 0;
    jint i = 0;
    jvm::Ref<TextureOp> op;
    jint inputCount = 0;
    jint j = 0;
    for (i = 0; i < opCount; i++) {
        op = Texture::decodeTextureOp(buf);
        if (op->getRequiredSpriteId() >= 0) {
            spriteCount++;
        }
        if (op->getRequiredTextureId() >= 0) {
            textureCount++;
        }
        inputCount = op->inputs.length();
        inputIndices[i] = jvm::JArray<jint>(inputCount);
        for (j = 0; j < inputCount; j++) {
            inputIndices[i][j] = buf->g1();
        }
        this->operations[i] = op;
    }
    this->requiredSpriteIds = jvm::JArray<jint>(spriteCount);
    this->requiredTextureIds = jvm::JArray<jint>(textureCount);
    spriteCount = 0;
    textureCount = 0;
    for (i = 0; i < opCount; i++) {
        op = this->operations[i];
        inputCount = op->inputs.length();
        for (j = 0; j < inputCount; j++) {
            op->inputs[j] = this->operations[inputIndices[i][j]];
        }
        j = op->getRequiredSpriteId();
        jint requiredTextureId = op->getRequiredTextureId();
        if (j > 0) {
            this->requiredSpriteIds[spriteCount++] = j;
        }
        if (requiredTextureId > 0) {
            this->requiredTextureIds[textureCount++] = requiredTextureId;
        }
        inputIndices[i] = nullptr;
    }
    this->colorOp = this->operations[buf->g1()];
    inputIndices = nullptr;
    this->alphaOp = this->operations[buf->g1()];
}

Texture::~Texture() {
}

// client!th.a (DI)V
void Texture::setBrightness(jdouble value) {
    if (Texture::brightness == value) {
        return;
    }
    for (jint i = 0; i < 256; i++) {
        jint mapped = jvm::d2i((std::pow((jdouble)i / 255.0, value) * 255.0));
        Texture::brightnessMap[i] = mapped > 255 ? 255 : mapped;
    }
    Texture::brightness = value;
}

// client!qk.a (BLclient!wa;)Lclient!j;
jvm::Ref<TextureOp> Texture::decodeTextureOp(jvm::Ref<Buffer> buf) {
    buf->g1();
    jint type = buf->g1();
    jvm::Ref<TextureOp> op = Texture::create(type);
    op->cacheHeight = buf->g1();
    jint opcodeCount = buf->g1();
    for (jint i = 0; i < opcodeCount; i++) {
        jint opcode = buf->g1();
        op->decode(opcode, buf);
    }
    op->postDecode();
    return op;
}

// client!sc.a (IZ)Lclient!j;
jvm::Ref<TextureOp> Texture::create(jint type) {
    if (type == 0) {
        return jvm::jnew<TextureOpMonochromeFill>();
    } else if (type == 1) {
        return jvm::jnew<TextureOpColorFill>();
    } else if (type == 2) {
        return jvm::jnew<TextureOpHorizontalGradient>();
    } else if (type == 3) {
        return jvm::jnew<TextureOpVerticalGradient>();
    } else if (type == 4) {
        return jvm::jnew<TextureOpBrickwork>();
    } else if (type == 5) {
        return jvm::jnew<TextureOpBoxBlur>();
    } else if (type == 6) {
        return jvm::jnew<TextureOpClamp>();
    } else if (type == 7) {
        return jvm::jnew<TextureOpCombine>();
    } else if (type == 8) {
        return jvm::jnew<TextureOpCurve>();
    } else if (type == 9) {
        return jvm::jnew<TextureOpFlip>();
    } else if (type == 10) {
        return jvm::jnew<TextureOpColorGradient>();
    } else if (type == 11) {
        return jvm::jnew<TextureOpColorMultiply>();
    } else if (type == 12) {
        return jvm::jnew<TextureOpWaveform>();
    } else if (type == 13) {
        return jvm::jnew<TextureOpNoise>();
    } else if (type == 14) {
        return jvm::jnew<TextureOpDiamond>();
    } else if (type == 15) {
        return jvm::jnew<TextureOpVoronoi>();
    } else if (type == 16) {
        return jvm::jnew<TextureOpSquareGrid>();
    } else if (type == 17) {
        return jvm::jnew<TextureOpHslAdjust>();
    } else if (type == 18) {
        return jvm::jnew<TextureOpTiledSprite>();
    } else if (type == 19) {
        return jvm::jnew<TextureOpPolarDistort>();
    } else if (type == 20) {
        return jvm::jnew<TextureOpTile>();
    } else if (type == 21) {
        return jvm::jnew<TextureOpInterpolate>();
    } else if (type == 22) {
        return jvm::jnew<TextureOpInvert>();
    } else if (type == 23) {
        return jvm::jnew<TextureOpKaleidoscope>();
    } else if (type == 24) {
        return jvm::jnew<TextureOpMonochrome>();
    } else if (type == 25) {
        return jvm::jnew<TextureOpColorReplace>();
    } else if (type == 26) {
        return jvm::jnew<TextureOpBinary>();
    } else if (type == 27) {
        return jvm::jnew<TextureOpStripes>();
    } else if (type == 28) {
        return jvm::jnew<TextureOpBarkPattern>();
    } else if (type == 29) {
        return jvm::jnew<TextureOpShapeRasterizer>();
    } else if (type == 30) {
        return jvm::jnew<TextureOpRange>();
    } else if (type == 31) {
        return jvm::jnew<TextureOpMandelbrot>();
    } else if (type == 32) {
        return jvm::jnew<TextureOpBumpMap>();
    } else if (type == 33) {
        return jvm::jnew<TextureOpNormalMap>();
    } else if (type == 34) {
        return jvm::jnew<TextureOpPerlinNoise>();
    } else if (type == 35) {
        return jvm::jnew<TextureOpEmboss>();
    } else if (type == 36) {
        return jvm::jnew<TextureOpTexture>();
    } else if (type == 37) {
        return jvm::jnew<TextureOpWaveInterference>();
    } else if (type == 38) {
        return jvm::jnew<TextureOpLineScatter>();
    } else if (type == 39) {
        return jvm::jnew<TextureOpSprite>();
    } else {
        return nullptr;
    }
}

// client!an.c (III)V
void Texture::setSize(jint height, jint newWidth) {
    if (Texture::width != newWidth) {
        Texture::widthFractions = jvm::JArray<jint>(newWidth);
        for (jint x = 0; x < newWidth; x++) {
            Texture::widthFractions[x] = jvm::idiv((x << 12), newWidth);
        }
        Texture::widthScale = newWidth == 64 ? 2048 : 4096;
        Texture::widthMask = newWidth - 1;
        Texture::width = newWidth;
    }
    if (Texture::height == height) {
        return;
    }
    if (Texture::width == height) {
        Texture::heightFractions = Texture::widthFractions;
    } else {
        Texture::heightFractions = jvm::JArray<jint>(height);
        for (jint y = 0; y < height; y++) {
            Texture::heightFractions[y] = jvm::idiv((y << 12), height);
        }
    }
    Texture::height = height;
    Texture::heightMask = height - 1;
}

// client!lc.a (IZIDILclient!ve;Lclient!m;Z)[I
jvm::JArray<jint> Texture::generateArgbPixels(jint texHeight, jboolean transpose, jint texWidth, jdouble brightnessValue, jvm::Ref<Js5> sprites, jvm::Ref<TextureProvider> texProvider, jboolean flipX) {
    Texture::setBrightness(brightnessValue);
    Texture::provider = texProvider;
    Texture::spritesArchive = sprites;
    Texture::setSize(texHeight, texWidth);
    jint i = 0;
    for (i = 0; i < this->operations.length(); i++) {
        this->operations[i]->allocateImageCache(texHeight, texWidth);
    }
    jvm::JArray<jint> pixels = jvm::JArray<jint>(texHeight * texWidth);
    jint xEnd = 0;
    jbyte xStep = 0;
    if (flipX) {
        xStep = (jbyte)-1;
        xEnd = -1;
        i = texWidth - 1;
    } else {
        xStep = (jbyte)1;
        i = 0;
        xEnd = texWidth;
    }
    jint destOff = 0;
    jint y = 0;
    for (y = 0; y < texHeight; y++) {
        if (transpose) {
            destOff = y;
        }
        jvm::JArray<jint> red;
        jvm::JArray<jint> green;
        jvm::JArray<jint> blue;
        if (this->colorOp->monochrome) {
            jvm::JArray<jint> mono = this->colorOp->getMonochromeOutput(y);
            red = mono;
            green = mono;
            blue = mono;
        } else {
            jvm::JArray<jvm::JArray<jint> > colorOutput = this->colorOp->getColorOutput(y);
            red = colorOutput[0];
            blue = colorOutput[2];
            green = colorOutput[1];
        }
        for (jint x = i; x != xEnd; x += xStep) {
            jint r = red[x] >> 4;
            if (r > 255) {
                r = 255;
            }
            if (r < 0) {
                r = 0;
            }
            r = Texture::brightnessMap[r];
            jint b = blue[x] >> 4;
            jint g = green[x] >> 4;
            if (g > 255) {
                g = 255;
            }
            if (g < 0) {
                g = 0;
            }
            if (b > 255) {
                b = 255;
            }
            g = Texture::brightnessMap[g];
            if (b < 0) {
                b = 0;
            }
            b = Texture::brightnessMap[b];
            pixels[destOff++] = (r << 16) + (g << 8) + b;
            if (transpose) {
                destOff += texWidth - 1;
            }
        }
    }
    for (y = 0; y < this->operations.length(); y++) {
        this->operations[y]->clearImageCache();
    }
    return pixels;
}

// client!lc.a (IIZLclient!m;DILclient!ve;)[B
jvm::JArray<jbyte> Texture::generateRgbaBytes(jint texHeight, jint texWidth, jboolean transpose, jvm::Ref<TextureProvider> texProvider, jdouble brightnessValue, jvm::Ref<Js5> sprites) {
    jvm::JArray<jbyte> bytes = jvm::JArray<jbyte>(texWidth * 4 * texHeight);
    Texture::setBrightness(brightnessValue);
    Texture::spritesArchive = sprites;
    Texture::provider = texProvider;
    Texture::setSize(texHeight, texWidth);
    jint i = 0;
    for (i = 0; i < this->operations.length(); i++) {
        this->operations[i]->allocateImageCache(texHeight, texWidth);
    }
    i = 0;
    jint y = 0;
    for (y = 0; y < texHeight; y++) {
        if (transpose) {
            i = y << 2;
        }
        jvm::JArray<jint> red;
        jvm::JArray<jint> green;
        jvm::JArray<jint> blue;
        jvm::JArray<jint> alpha;
        if (this->colorOp->monochrome) {
            alpha = this->colorOp->getMonochromeOutput(y);
            red = alpha;
            green = alpha;
            blue = alpha;
        } else {
            jvm::JArray<jvm::JArray<jint> > colorOutput = this->colorOp->getColorOutput(y);
            red = colorOutput[0];
            green = colorOutput[1];
            blue = colorOutput[2];
        }
        if (this->alphaOp->monochrome) {
            alpha = this->alphaOp->getMonochromeOutput(y);
        } else {
            alpha = this->alphaOp->getColorOutput(y)[0];
        }
        for (jint x = texWidth - 1; x >= 0; x--) {
            jint r = red[x] >> 4;
            if (r > 255) {
                r = 255;
            }
            if (r < 0) {
                r = 0;
            }
            jint g = green[x] >> 4;
            if (g > 255) {
                g = 255;
            }
            jint b = blue[x] >> 4;
            if (b > 255) {
                b = 255;
            }
            r = Texture::brightnessMap[r];
            if (b < 0) {
                b = 0;
            }
            if (g < 0) {
                g = 0;
            }
            g = Texture::brightnessMap[g];
            b = Texture::brightnessMap[b];
            jint a = 0;
            if (r == 0 && g == 0 && b == 0) {
                a = 0;
            } else {
                a = alpha[x] >> 4;
                if (a > 255) {
                    a = 255;
                }
                if (a < 0) {
                    a = 0;
                }
            }
            bytes[i++] = (jbyte)r;
            bytes[i++] = (jbyte)g;
            bytes[i++] = (jbyte)b;
            bytes[i++] = (jbyte)a;
            if (transpose) {
                i += (texWidth << 2) - 4;
            }
        }
    }
    for (y = 0; y < this->operations.length(); y++) {
        this->operations[y]->clearImageCache();
    }
    return bytes;
}

// client!lc.a (ZLclient!m;Lclient!ve;)Z
jboolean Texture::isReady(jvm::Ref<TextureProvider> texProvider, jvm::Ref<Js5> sprites) {
    jint i = 0;
    if (Texture::spriteGroupId > 0) {
        for (i = 0; i < this->requiredSpriteIds.length(); i++) {
            if (!sprites->isFileReady(this->requiredSpriteIds[i], Texture::spriteGroupId)) {
                return false;
            }
        }
    } else {
        for (i = 0; i < this->requiredSpriteIds.length(); i++) {
            if (!sprites->isFileReady(this->requiredSpriteIds[i])) {
                return false;
            }
        }
    }
    for (i = 0; i < this->requiredTextureIds.length(); i++) {
        if (!texProvider->isTextureLoaded(this->requiredTextureIds[i])) {
            return false;
        }
    }
    return true;
}

// static initializers, in Java's textual order
void Texture::clinit() {
    brightnessMap = jvm::JArray<jint>(256);
}


} // namespace rt4
