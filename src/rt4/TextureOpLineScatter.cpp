#include "rt4/TextureOpLineScatter.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/RandomUtils.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpLineScatter::TextureOpLineScatter() : TextureOp(0, true) {
}

TextureOpLineScatter::~TextureOpLineScatter() {
}

void TextureOpLineScatter::postDecode() {
    TextureOp::createTrigonometryTables();
}

void TextureOpLineScatter::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        seed = buf->g1();
    } else if (opcode == 1) {
        lineCount = buf->g2();
    } else if (opcode == 2) {
        lineLength = buf->g1();
    } else if (opcode == 3) {
        baseAngle = buf->g2();
    } else if (opcode == 4) {
        angleSpread = buf->g2();
    }
}

jvm::JArray<int> TextureOpLineScatter::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int halfSpread = angleSpread >> 1;
        jvm::JArray<jvm::JArray<int> > allRows = monochromeImageCache->getAll();
        jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)seed);
        for (int i = 0; i < lineCount; i++) {
            int angle = angleSpread > 0 ? baseAngle + RandomUtils::nextInt(angleSpread, rng) - halfSpread : baseAngle;
            int x0 = RandomUtils::nextInt(Texture::width, rng);
            int trigIdx = (angle >> 4) & 0xFF;
            int y0 = RandomUtils::nextInt(Texture::height, rng);
            int x1 = x0 + ((lineLength * TextureOp::COSINE[trigIdx]) >> 12);
            int y1 = y0 + ((TextureOp::SINE[trigIdx] * lineLength) >> 12);
            int dx = x1 - x0;
            int dy = y1 - y0;
            if ((dx != 0) || (dy != 0)) {
                if (dx < 0) {
                    dx = -dx;
                }
                if (dy < 0) {
                    dy = -dy;
                }
                bool steep = dy > dx;
                int tmp = 0;
                int tmp2 = 0;
                if (steep) {
                    tmp = x0;
                    tmp2 = x1;
                    x1 = y1;
                    y1 = tmp2;
                    x0 = y0;
                    y0 = tmp;
                }
                if (x0 > x1) {
                    tmp = x0;
                    tmp2 = y0;
                    x0 = x1;
                    y0 = y1;
                    y1 = tmp2;
                    x1 = tmp;
                }
                tmp2 = x1 - x0;
                int deltaY = y1 - y0;
                tmp = y0;
                if (deltaY < 0) {
                    deltaY = -deltaY;
                }
                int error = -tmp2 / 2;
                int baseIntensity = 1024 - (RandomUtils::nextInt(4096, rng) >> 2);
                int yStep = y1 <= y0 ? -1 : 1;
                int intensityStep = jvm::idiv(2048, tmp2);
                for (int x = x0; x < x1; x++) {
                    error += deltaY;
                    int intensity = intensityStep * (x - x0) + baseIntensity + 1024;
                    int maskedY = tmp & Texture::heightMask;
                    if (error > 0) {
                        error += -tmp2;
                        tmp += yStep;
                    }
                    int maskedX = Texture::widthMask & x;
                    if (steep) {
                        allRows[maskedY][maskedX] = intensity;
                    } else {
                        allRows[maskedX][maskedY] = intensity;
                    }
                }
            }
        }
    }
    return output;
}

} // namespace rt4
