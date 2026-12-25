#include "rt4/TextureOpSquareGrid.h"

#include "rt4/Buffer.h"
#include "rt4/ColorImageCache.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

TextureOpSquareGrid::TextureOpSquareGrid() : TextureOp(0, true) {
}

TextureOpSquareGrid::~TextureOpSquareGrid() {
}

void TextureOpSquareGrid::decode(int opcode, jvm::Ref<Buffer> buffer) {
    if (opcode == 0) {
        repeatX = buffer->g1();
    } else if (opcode == 1) {
        repeatY = buffer->g1();
    } else if (opcode == 2) {
        borderSize = buffer->g2();
    }
}

jvm::JArray<int> TextureOpSquareGrid::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        for (int i = 0; i < Texture::width; i++) {
            int colFraction = Texture::widthFractions[i];
            int rowFraction = Texture::heightFractions[row];
            int cellX = (repeatX * colFraction) >> 12;
            int cellY = (rowFraction * repeatY) >> 12;
            int fracX = repeatX * (jvm::irem(colFraction, (jvm::idiv(4096, repeatX))));
            int fracY = jvm::irem(rowFraction, (jvm::idiv(4096, repeatY))) * repeatY;
            if (borderSize > fracY) {
                for (cellX -= cellY; cellX < 0; cellX += 4) {
                }
                while (cellX > 3) {
                    cellX -= 4;
                }
                if (cellX != 1) {
                    output[i] = 0;
                    continue;
                }
                if (borderSize > fracX) {
                    output[i] = 0;
                    continue;
                }
            }
            if (fracX < borderSize) {
                for (cellX -= cellY; cellX < 0; cellX += 4) {
                }
                while (cellX > 3) {
                    cellX -= 4;
                }
                if (cellX > 0) {
                    output[i] = 0;
                    continue;
                }
            }
            output[i] = 4096;
        }
    }
    return output;
}

} // namespace rt4
