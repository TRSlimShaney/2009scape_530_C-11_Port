#include "graphics/Texture.h"

#include <cmath>

#include "cache/Js5.h"
#include "core/Buffer.h"
#include "graphics/ops/TextureOp.h"
#include "graphics/ops/TextureOpBarkPattern.h"
#include "graphics/ops/TextureOpBinary.h"
#include "graphics/ops/TextureOpBoxBlur.h"
#include "graphics/ops/TextureOpBrickwork.h"
#include "graphics/ops/TextureOpBumpMap.h"
#include "graphics/ops/TextureOpClamp.h"
#include "graphics/ops/TextureOpColorFill.h"
#include "graphics/ops/TextureOpColorGradient.h"
#include "graphics/ops/TextureOpColorMultiply.h"
#include "graphics/ops/TextureOpColorReplace.h"
#include "graphics/ops/TextureOpCombine.h"
#include "graphics/ops/TextureOpCurve.h"
#include "graphics/ops/TextureOpDiamond.h"
#include "graphics/ops/TextureOpEmboss.h"
#include "graphics/ops/TextureOpFlip.h"
#include "graphics/ops/TextureOpHorizontalGradient.h"
#include "graphics/ops/TextureOpHslAdjust.h"
#include "graphics/ops/TextureOpInterpolate.h"
#include "graphics/ops/TextureOpInvert.h"
#include "graphics/ops/TextureOpKaleidoscope.h"
#include "graphics/ops/TextureOpLineScatter.h"
#include "graphics/ops/TextureOpMandelbrot.h"
#include "graphics/ops/TextureOpMonochrome.h"
#include "graphics/ops/TextureOpMonochromeFill.h"
#include "graphics/ops/TextureOpNoise.h"
#include "graphics/ops/TextureOpNormalMap.h"
#include "graphics/ops/TextureOpPerlinNoise.h"
#include "graphics/ops/TextureOpPolarDistort.h"
#include "graphics/ops/TextureOpRange.h"
#include "graphics/ops/TextureOpShapeRasterizer.h"
#include "graphics/ops/TextureOpSprite.h"
#include "graphics/ops/TextureOpSquareGrid.h"
#include "graphics/ops/TextureOpStripes.h"
#include "graphics/ops/TextureOpTexture.h"
#include "graphics/ops/TextureOpTile.h"
#include "graphics/ops/TextureOpTiledSprite.h"
#include "graphics/ops/TextureOpVerticalGradient.h"
#include "graphics/ops/TextureOpVoronoi.h"
#include "graphics/ops/TextureOpWaveform.h"
#include "graphics/ops/TextureOpWaveInterference.h"
#include "graphics/TextureProvider.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<int> Texture::brightnessMap = Array<int>(256);
constexpr int Texture::spriteGroupId;
double Texture::brightness = -1.0;
Ref<TextureProvider> Texture::provider;
int Texture::width;
Ref<Js5> Texture::spritesArchive;
int Texture::height;
Array<int> Texture::widthFractions;
int Texture::heightMask;
int Texture::widthMask;
int Texture::widthScale;
Array<int> Texture::heightFractions;

Texture::Texture(Ref<Buffer> buf) {
    int opCount = buf->g1();
    operations = Array<Ref<TextureOp>>(opCount);
    Array<Array<int>> inputIndices = Array<Array<int>>(opCount);
    int textureCount = 0;
    int spriteCount = 0;
    int i = 0;
    Ref<TextureOp> op;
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
        inputIndices[i] = Array<int>(inputCount);
        for (j = 0; j < inputCount; j++) {
            inputIndices[i][j] = buf->g1();
        }
        operations[i] = op;
    }
    requiredSpriteIds = Array<int>(spriteCount);
    requiredTextureIds = Array<int>(textureCount);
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

Texture::~Texture() = default;

void Texture::setBrightness(double value) {
    if (brightness == value) {
        return;
    }
    for (int i = 0; i < 256; i++) {
        int mapped = truncToInt(std::pow((double)i / 255.0, value) * 255.0);
        brightnessMap[i] = mapped > 255 ? 255 : mapped;
    }
    brightness = value;
}

Ref<TextureOp> Texture::decodeTextureOp(Ref<Buffer> buf) {
    buf->g1();
    int type = buf->g1();
    Ref<TextureOp> op = Texture::create(type);
    op->cacheHeight = buf->g1();
    int opcodeCount = buf->g1();
    for (int i = 0; i < opcodeCount; i++) {
        int opcode = buf->g1();
        op->decode(opcode, buf);
    }
    op->postDecode();
    return op;
}

Ref<TextureOp> Texture::create(int type) {
    if (type == 0) {
        return makeRef<TextureOpMonochromeFill>();
    } else if (type == 1) {
        return makeRef<TextureOpColorFill>();
    } else if (type == 2) {
        return makeRef<TextureOpHorizontalGradient>();
    } else if (type == 3) {
        return makeRef<TextureOpVerticalGradient>();
    } else if (type == 4) {
        return makeRef<TextureOpBrickwork>();
    } else if (type == 5) {
        return makeRef<TextureOpBoxBlur>();
    } else if (type == 6) {
        return makeRef<TextureOpClamp>();
    } else if (type == 7) {
        return makeRef<TextureOpCombine>();
    } else if (type == 8) {
        return makeRef<TextureOpCurve>();
    } else if (type == 9) {
        return makeRef<TextureOpFlip>();
    } else if (type == 10) {
        return makeRef<TextureOpColorGradient>();
    } else if (type == 11) {
        return makeRef<TextureOpColorMultiply>();
    } else if (type == 12) {
        return makeRef<TextureOpWaveform>();
    } else if (type == 13) {
        return makeRef<TextureOpNoise>();
    } else if (type == 14) {
        return makeRef<TextureOpDiamond>();
    } else if (type == 15) {
        return makeRef<TextureOpVoronoi>();
    } else if (type == 16) {
        return makeRef<TextureOpSquareGrid>();
    } else if (type == 17) {
        return makeRef<TextureOpHslAdjust>();
    } else if (type == 18) {
        return makeRef<TextureOpTiledSprite>();
    } else if (type == 19) {
        return makeRef<TextureOpPolarDistort>();
    } else if (type == 20) {
        return makeRef<TextureOpTile>();
    } else if (type == 21) {
        return makeRef<TextureOpInterpolate>();
    } else if (type == 22) {
        return makeRef<TextureOpInvert>();
    } else if (type == 23) {
        return makeRef<TextureOpKaleidoscope>();
    } else if (type == 24) {
        return makeRef<TextureOpMonochrome>();
    } else if (type == 25) {
        return makeRef<TextureOpColorReplace>();
    } else if (type == 26) {
        return makeRef<TextureOpBinary>();
    } else if (type == 27) {
        return makeRef<TextureOpStripes>();
    } else if (type == 28) {
        return makeRef<TextureOpBarkPattern>();
    } else if (type == 29) {
        return makeRef<TextureOpShapeRasterizer>();
    } else if (type == 30) {
        return makeRef<TextureOpRange>();
    } else if (type == 31) {
        return makeRef<TextureOpMandelbrot>();
    } else if (type == 32) {
        return makeRef<TextureOpBumpMap>();
    } else if (type == 33) {
        return makeRef<TextureOpNormalMap>();
    } else if (type == 34) {
        return makeRef<TextureOpPerlinNoise>();
    } else if (type == 35) {
        return makeRef<TextureOpEmboss>();
    } else if (type == 36) {
        return makeRef<TextureOpTexture>();
    } else if (type == 37) {
        return makeRef<TextureOpWaveInterference>();
    } else if (type == 38) {
        return makeRef<TextureOpLineScatter>();
    } else if (type == 39) {
        return makeRef<TextureOpSprite>();
    } else {
        return nullptr;
    }
}

void Texture::setSize(int height, int newWidth) {
    if (width != newWidth) {
        widthFractions = Array<int>(newWidth);
        for (int x = 0; x < newWidth; x++) {
            widthFractions[x] = divide(x << 12, newWidth);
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
        heightFractions = Array<int>(height);
        for (int y = 0; y < height; y++) {
            heightFractions[y] = divide(y << 12, height);
        }
    }
    Texture::height = height;
    heightMask = height - 1;
}

Array<int> Texture::generateArgbPixels(int texHeight, bool transpose, int texWidth, double brightnessValue, Ref<Js5> sprites, Ref<TextureProvider> texProvider, bool flipX) {
    setBrightness(brightnessValue);
    provider = texProvider;
    spritesArchive = sprites;
    setSize(texHeight, texWidth);
    int i = 0;
    for (i = 0; i < operations.length(); i++) {
        operations[i]->allocateImageCache(texHeight, texWidth);
    }
    Array<int> pixels = Array<int>(texHeight * texWidth);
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
        Array<int> red;
        Array<int> green;
        Array<int> blue;
        if (colorOp->monochrome) {
            Array<int> mono = colorOp->getMonochromeOutput(y);
            red = mono;
            green = mono;
            blue = mono;
        } else {
            Array<Array<int>> colorOutput = colorOp->getColorOutput(y);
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

Array<int8_t> Texture::generateRgbaBytes(int texHeight, int texWidth, bool transpose, Ref<TextureProvider> texProvider, double brightnessValue, Ref<Js5> sprites) {
    Array<int8_t> bytes = Array<int8_t>(texWidth * 4 * texHeight);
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
        Array<int> red;
        Array<int> green;
        Array<int> blue;
        Array<int> alpha;
        if (colorOp->monochrome) {
            alpha = colorOp->getMonochromeOutput(y);
            red = alpha;
            green = alpha;
            blue = alpha;
        } else {
            Array<Array<int>> colorOutput = colorOp->getColorOutput(y);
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

bool Texture::isReady(Ref<TextureProvider> texProvider, Ref<Js5> sprites) {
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

} // namespace rt4
