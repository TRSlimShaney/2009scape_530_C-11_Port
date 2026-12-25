#include "rt4/TextureOpBrickwork.h"

#include "rt4/ArrayUtils.h"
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

TextureOpBrickwork::TextureOpBrickwork() : TextureOp(0, true) {
}

TextureOpBrickwork::~TextureOpBrickwork() {
}

void TextureOpBrickwork::postDecode() {
    buildLookupTable();
}

void TextureOpBrickwork::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        columns = buf->g1();
    } else if (opcode == 1) {
        rows = buf->g1();
    } else if (opcode == 2) {
        columnJitter = buf->g2();
    } else if (opcode == 3) {
        rowJitter = buf->g2();
    } else if (opcode == 4) {
        columnOffset = buf->g2();
    } else if (opcode == 5) {
        scrollOffsetY = buf->g2();
    } else if (opcode == 6) {
        mortarSize = buf->g2();
    } else if (opcode == 7) {
        colorVariation = buf->g2();
    }
}

void TextureOpBrickwork::buildLookupTable() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)rows);
    rowHeight = jvm::idiv(4096, rows);
    halfMortarSize = mortarSize / 2;
    columnPositions = jvm::newArray2D<int>(rows, columns + 1);
    int halfRowHeight = rowHeight / 2;
    rowPositions = jvm::JArray<int>(rows + 1);
    cellBrightness = jvm::newArray2D<int>(rows, columns);
    columnWidth = jvm::idiv(4096, columns);
    rowPositions[0] = 0;
    int halfColWidth = columnWidth / 2;
    for (int r = 0; r < rows; r++) {
        int height = 0;
        int jitter = 0;
        if (r > 0) {
            height = rowHeight;
            jitter = ((RandomUtils::nextInt(4096, rng) - 2048) * rowJitter) >> 12;
            int adjustedHeight = height + ((jitter * halfRowHeight) >> 12);
            rowPositions[r] = rowPositions[r - 1] + adjustedHeight;
        }
        columnPositions[r][0] = 0;
        for (height = 0; height < columns; height++) {
            if (height > 0) {
                jitter = columnWidth;
                int colJitter = ((RandomUtils::nextInt(4096, rng) - 2048) * columnJitter) >> 12;
                jitter += (halfColWidth * colJitter) >> 12;
                columnPositions[r][height] = columnPositions[r][height - 1] + jitter;
            }
            cellBrightness[r][height] = colorVariation <= 0 ? 4096 : 4096 - RandomUtils::nextInt(colorVariation, rng);
        }
        columnPositions[r][columns] = 4096;
    }
    rowPositions[rows] = 4096;
}

jvm::JArray<int> TextureOpBrickwork::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int rowIdx = 0;
        int y = 0;
        for (y = Texture::heightFractions[row] + scrollOffsetY; y < 0; y += 4096) {
        }
        while (y > 4096) {
            y -= 4096;
        }
        while (rows > rowIdx && y >= rowPositions[rowIdx]) {
            rowIdx++;
        }
        int brickRow = rowIdx - 1;
        int rowEnd = rowPositions[rowIdx];
        bool evenRow = (rowIdx & 0x1) == 0;
        int rowStart = rowPositions[rowIdx - 1];
        if (rowStart + halfMortarSize < y && rowEnd - halfMortarSize > y) {
            for (int col = 0; col < Texture::width; col++) {
                int colIdx = 0;
                int offset = evenRow ? columnOffset : -columnOffset;
                int x = 0;
                for (x = Texture::widthFractions[col] + ((columnWidth * offset) >> 12); x < 0; x += 4096) {
                }
                while (x > 4096) {
                    x -= 4096;
                }
                while (columns > colIdx && x >= columnPositions[brickRow][colIdx]) {
                    colIdx++;
                }
                int colEnd = columnPositions[brickRow][colIdx];
                int brickCol = colIdx - 1;
                int colStart = columnPositions[brickRow][brickCol];
                if (colStart + halfMortarSize < x && colEnd - halfMortarSize > x) {
                    output[col] = cellBrightness[brickRow][brickCol];
                } else {
                    output[col] = 0;
                }
            }
        } else {
            ArrayUtils::fill(output, 0, Texture::width, 0);
        }
    }
    return output;
}

} // namespace rt4
