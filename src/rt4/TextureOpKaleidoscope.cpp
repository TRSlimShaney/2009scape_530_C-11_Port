#include "rt4/TextureOpKaleidoscope.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/MonochromeImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

int TextureOpKaleidoscope::mappedY = 0;
int TextureOpKaleidoscope::mappedX = 0;

TextureOpKaleidoscope::TextureOpKaleidoscope() : TextureOp(1, false) {
}

TextureOpKaleidoscope::~TextureOpKaleidoscope() {
}

void TextureOpKaleidoscope::mapPolarSector(int row, int col) {
    int x = Texture::widthFractions[col];
    int y = Texture::heightFractions[row];
    float angle = (float)std::atan2((double)(x - 2048), (double)(y - 2048));
    if ((double)angle >= -3.141592653589793 && -2.356194490192345 >= (double)angle) {
        mappedY = row;
        mappedX = col;
    } else if ((double)angle <= -1.5707963267948966 && -2.356194490192345 <= (double)angle) {
        mappedX = row;
        mappedY = col;
    } else if ((double)angle <= -0.7853981633974483 && (double)angle >= -1.5707963267948966) {
        mappedX = Texture::width - row;
        mappedY = col;
    } else if (angle <= 0.0f && (double)angle >= -0.7853981633974483) {
        mappedX = col;
        mappedY = Texture::height - row;
    } else if (angle >= 0.0f && (double)angle <= 0.7853981633974483) {
        mappedX = Texture::width - col;
        mappedY = Texture::height - row;
    } else if ((double)angle >= 0.7853981633974483 && (double)angle <= 1.5707963267948966) {
        mappedX = Texture::width - row;
        mappedY = Texture::height - col;
    } else if ((double)angle >= 1.5707963267948966 && (double)angle <= 2.356194490192345) {
        mappedY = Texture::height - col;
        mappedX = row;
    } else if ((double)angle >= 2.356194490192345 && (double)angle <= 3.141592653589793) {
        mappedX = Texture::width - col;
        mappedY = row;
    }
    mappedX &= Texture::widthMask;
    mappedY &= Texture::heightMask;
}

void TextureOpKaleidoscope::decode(int opcode, Ref<Buffer> buf) {
    if (opcode == 0) {
        monochrome = buf->g1() == 1;
    }
}

JArray<int> TextureOpKaleidoscope::getMonochromeOutput(int row) {
    JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        for (int i = 0; i < Texture::width; i++) {
            mapPolarSector(row, i);
            JArray<int> input = getChildMonochromeOutput(0, mappedY);
            output[i] = input[mappedX];
        }
    }
    return output;
}

JArray<JArray<int>> TextureOpKaleidoscope::getColorOutput(int row) {
    JArray<JArray<int>> output = colorImageCache->get(row);
    if (colorImageCache->invalid) {
        JArray<int> destR = output[0];
        JArray<int> destB = output[2];
        JArray<int> destG = output[1];
        for (int i = 0; i < Texture::width; i++) {
            mapPolarSector(row, i);
            JArray<JArray<int>> input = getChildColorOutput(mappedY, 0);
            destR[i] = input[0][mappedX];
            destG[i] = input[1][mappedX];
            destB[i] = input[2][mappedX];
        }
    }
    return output;
}

} // namespace rt4
