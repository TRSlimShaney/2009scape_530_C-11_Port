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

jvm::JArray<int> Texture::brightnessMap;
constexpr int Texture::spriteGroupId;
double Texture::brightness = -1.0;
jvm::Ref<TextureProvider> Texture::provider;
int Texture::width;
jvm::Ref<Js5> Texture::spritesArchive;
int Texture::height;
jvm::JArray<int> Texture::widthFractions;
int Texture::heightMask;
int Texture::widthMask;
int Texture::widthScale;
jvm::JArray<int> Texture::heightFractions;

Texture::Texture(jvm::Ref<Buffer> buf) {
    int opCount = buf->g1();
    operations = jvm::JArray<jvm::Ref<TextureOp> >(opCount);
    jvm::JArray<jvm::JArray<int> > inputIndices = jvm::JArray<jvm::JArray<int> >(opCount);
    int textureCount = 0;
    int spriteCount = 0;
    int i = 0;
    jvm::Ref<TextureOp> op;
    int inputCount = 0;
    int j = 0;
    for (i = 0; i < opCount; i++) {
        op = decodeTextureOp(buf);
        if (op->getRequiredSpriteId() >= 0) {
            spriteCount++;
        }
        if (op->getRequiredTextureId() >= 0) {
            textureCount++;
        }
        inputCount = op->inputs.length();
        inputIndices[i] = jvm::JArray<int>(inputCount);
        for (j = 0; j < inputCount; j++) {
            inputIndices[i][j] = buf->g1();
        }
        operations[i] = op;
    }
    requiredSpriteIds = jvm::JArray<int>(spriteCount);
    requiredTextureIds = jvm::JArray<int>(textureCount);
    spriteCount = 0;
    textureCount = 0;
    for (i = 0; i < opCount; i++) {
        op = operations[i];
        inputCount = op->inputs.length();
        for (j = 0; j < inputCount; j++) {
            op->inputs[j] = operations[inputIndices[i][j]];
        }
        j = op->getRequiredSpriteId();
        int requiredTextureId = op->getRequiredTextureId();
        if (j > 0) {
            requiredSpriteIds[spriteCount++] = j;
        }
        if (requiredTextureId > 0) {
            requiredTextureIds[textureCount++] = requiredTextureId;
        }
        inputIndices[i] = nullptr;
    }
    colorOp = operations[buf->g1()];
    inputIndices = nullptr;
    alphaOp = operations[buf->g1()];
}

Texture::~Texture() {
}

void Texture::setBrightness(double value) {
    if (brightness == value) {
        return;
    }
    for (int i = 0; i < 256; i++) {
        int mapped = jvm::d2i((std::pow((double)i / 255.0, value) * 255.0));
        brightnessMap[i] = mapped > 255 ? 255 : mapped;
    }
    brightness = value;
}

jvm::Ref<TextureOp> Texture::decodeTextureOp(jvm::Ref<Buffer> buf) {
    buf->g1();
    int type = buf->g1();
    jvm::Ref<TextureOp> op = Texture::create(type);
    op->cacheHeight = buf->g1();
    int opcodeCount = buf->g1();
    for (int i = 0; i < opcodeCount; i++) {
        int opcode = buf->g1();
        op->decode(opcode, buf);
    }
    op->postDecode();
    return op;
}

jvm::Ref<TextureOp> Texture::create(int type) {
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

void Texture::setSize(int height, int newWidth) {
    if (width != newWidth) {
        widthFractions = jvm::JArray<int>(newWidth);
        for (int x = 0; x < newWidth; x++) {
            widthFractions[x] = jvm::idiv((x << 12), newWidth);
        }
        widthScale = newWidth == 64 ? 2048 : 4096;
        widthMask = newWidth - 1;
        width = newWidth;
    }
    if (Texture::height == height) {
        return;
    }
    if (width == height) {
        heightFractions = widthFractions;
    } else {
        heightFractions = jvm::JArray<int>(height);
        for (int y = 0; y < height; y++) {
            heightFractions[y] = jvm::idiv((y << 12), height);
        }
    }
    Texture::height = height;
    heightMask = height - 1;
}

jvm::JArray<int> Texture::generateArgbPixels(int texHeight, bool transpose, int texWidth, double brightnessValue, jvm::Ref<Js5> sprites, jvm::Ref<TextureProvider> texProvider, bool flipX) {
    setBrightness(brightnessValue);
    provider = texProvider;
    spritesArchive = sprites;
    setSize(texHeight, texWidth);
    int i = 0;
    for (i = 0; i < operations.length(); i++) {
        operations[i]->allocateImageCache(texHeight, texWidth);
    }
    jvm::JArray<int> pixels = jvm::JArray<int>(texHeight * texWidth);
    int xEnd = 0;
    int8_t xStep = 0;
    if (flipX) {
        xStep = (int8_t)-1;
        xEnd = -1;
        i = texWidth - 1;
    } else {
        xStep = (int8_t)1;
        i = 0;
        xEnd = texWidth;
    }
    int destOff = 0;
    int y = 0;
    for (y = 0; y < texHeight; y++) {
        if (transpose) {
            destOff = y;
        }
        jvm::JArray<int> red;
        jvm::JArray<int> green;
        jvm::JArray<int> blue;
        if (colorOp->monochrome) {
            jvm::JArray<int> mono = colorOp->getMonochromeOutput(y);
            red = mono;
            green = mono;
            blue = mono;
        } else {
            jvm::JArray<jvm::JArray<int> > colorOutput = colorOp->getColorOutput(y);
            red = colorOutput[0];
            blue = colorOutput[2];
            green = colorOutput[1];
        }
        for (int x = i; x != xEnd; x += xStep) {
            int r = red[x] >> 4;
            if (r > 255) {
                r = 255;
            }
            if (r < 0) {
                r = 0;
            }
            r = brightnessMap[r];
            int b = blue[x] >> 4;
            int g = green[x] >> 4;
            if (g > 255) {
                g = 255;
            }
            if (g < 0) {
                g = 0;
            }
            if (b > 255) {
                b = 255;
            }
            g = brightnessMap[g];
            if (b < 0) {
                b = 0;
            }
            b = brightnessMap[b];
            pixels[destOff++] = (r << 16) + (g << 8) + b;
            if (transpose) {
                destOff += texWidth - 1;
            }
        }
    }
    for (y = 0; y < operations.length(); y++) {
        operations[y]->clearImageCache();
    }
    return pixels;
}

jvm::JArray<int8_t> Texture::generateRgbaBytes(int texHeight, int texWidth, bool transpose, jvm::Ref<TextureProvider> texProvider, double brightnessValue, jvm::Ref<Js5> sprites) {
    jvm::JArray<int8_t> bytes = jvm::JArray<int8_t>(texWidth * 4 * texHeight);
    setBrightness(brightnessValue);
    spritesArchive = sprites;
    provider = texProvider;
    setSize(texHeight, texWidth);
    int i = 0;
    for (i = 0; i < operations.length(); i++) {
        operations[i]->allocateImageCache(texHeight, texWidth);
    }
    i = 0;
    int y = 0;
    for (y = 0; y < texHeight; y++) {
        if (transpose) {
            i = y << 2;
        }
        jvm::JArray<int> red;
        jvm::JArray<int> green;
        jvm::JArray<int> blue;
        jvm::JArray<int> alpha;
        if (colorOp->monochrome) {
            alpha = colorOp->getMonochromeOutput(y);
            red = alpha;
            green = alpha;
            blue = alpha;
        } else {
            jvm::JArray<jvm::JArray<int> > colorOutput = colorOp->getColorOutput(y);
            red = colorOutput[0];
            green = colorOutput[1];
            blue = colorOutput[2];
        }
        if (alphaOp->monochrome) {
            alpha = alphaOp->getMonochromeOutput(y);
        } else {
            alpha = alphaOp->getColorOutput(y)[0];
        }
        for (int x = texWidth - 1; x >= 0; x--) {
            int r = red[x] >> 4;
            if (r > 255) {
                r = 255;
            }
            if (r < 0) {
                r = 0;
            }
            int g = green[x] >> 4;
            if (g > 255) {
                g = 255;
            }
            int b = blue[x] >> 4;
            if (b > 255) {
                b = 255;
            }
            r = brightnessMap[r];
            if (b < 0) {
                b = 0;
            }
            if (g < 0) {
                g = 0;
            }
            g = brightnessMap[g];
            b = brightnessMap[b];
            int a = 0;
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
            bytes[i++] = (int8_t)r;
            bytes[i++] = (int8_t)g;
            bytes[i++] = (int8_t)b;
            bytes[i++] = (int8_t)a;
            if (transpose) {
                i += (texWidth << 2) - 4;
            }
        }
    }
    for (y = 0; y < operations.length(); y++) {
        operations[y]->clearImageCache();
    }
    return bytes;
}

bool Texture::isReady(jvm::Ref<TextureProvider> texProvider, jvm::Ref<Js5> sprites) {
    int i = 0;
    if (spriteGroupId > 0) {
        for (i = 0; i < requiredSpriteIds.length(); i++) {
            if (!sprites->isFileReady(requiredSpriteIds[i], spriteGroupId)) {
                return false;
            }
        }
    } else {
        for (i = 0; i < requiredSpriteIds.length(); i++) {
            if (!sprites->isFileReady(requiredSpriteIds[i])) {
                return false;
            }
        }
    }
    for (i = 0; i < requiredTextureIds.length(); i++) {
        if (!texProvider->isTextureLoaded(requiredTextureIds[i])) {
            return false;
        }
    }
    return true;
}

// static initializers, in Java's textual order
void Texture::clinit() {
    brightnessMap = jvm::JArray<int>(256);
}

} // namespace rt4
