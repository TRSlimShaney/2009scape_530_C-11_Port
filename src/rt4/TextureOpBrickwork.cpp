// rt4/TextureOpBrickwork.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpBrickwork ----------------------------------------------------

// client!mc.<init> ()V
TextureOpBrickwork::TextureOpBrickwork() : TextureOp(0, true) {
}

TextureOpBrickwork::~TextureOpBrickwork() {
}

// client!mc.e (I)V
void TextureOpBrickwork::postDecode() {
    this->buildLookupTable();
}

// client!mc.a (ILclient!wa;Z)V
void TextureOpBrickwork::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->columns = buf->g1();
    } else if (opcode == 1) {
        this->rows = buf->g1();
    } else if (opcode == 2) {
        this->columnJitter = buf->g2();
    } else if (opcode == 3) {
        this->rowJitter = buf->g2();
    } else if (opcode == 4) {
        this->columnOffset = buf->g2();
    } else if (opcode == 5) {
        this->scrollOffsetY = buf->g2();
    } else if (opcode == 6) {
        this->mortarSize = buf->g2();
    } else if (opcode == 7) {
        this->colorVariation = buf->g2();
    }
}

// client!mc.i (I)V
void TextureOpBrickwork::buildLookupTable() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)this->rows);
    this->rowHeight = jvm::idiv(4096, this->rows);
    this->halfMortarSize = this->mortarSize / 2;
    this->columnPositions = jvm::newArray2D<jint>(this->rows, this->columns + 1);
    jint halfRowHeight = this->rowHeight / 2;
    this->rowPositions = jvm::JArray<jint>(this->rows + 1);
    this->cellBrightness = jvm::newArray2D<jint>(this->rows, this->columns);
    this->columnWidth = jvm::idiv(4096, this->columns);
    this->rowPositions[0] = 0;
    jint halfColWidth = this->columnWidth / 2;
    for (jint r = 0; r < this->rows; r++) {
        jint height = 0;
        jint jitter = 0;
        if (r > 0) {
            height = this->rowHeight;
            jitter = ((RandomUtils::nextInt(4096, rng) - 2048) * this->rowJitter) >> 12;
            jint adjustedHeight = height + ((jitter * halfRowHeight) >> 12);
            this->rowPositions[r] = this->rowPositions[r - 1] + adjustedHeight;
        }
        this->columnPositions[r][0] = 0;
        for (height = 0; height < this->columns; height++) {
            if (height > 0) {
                jitter = this->columnWidth;
                jint colJitter = ((RandomUtils::nextInt(4096, rng) - 2048) * this->columnJitter) >> 12;
                jitter += (halfColWidth * colJitter) >> 12;
                this->columnPositions[r][height] = this->columnPositions[r][height - 1] + jitter;
            }
            this->cellBrightness[r][height] = this->colorVariation <= 0 ? 4096 : 4096 - RandomUtils::nextInt(this->colorVariation, rng);
        }
        this->columnPositions[r][this->columns] = 4096;
    }
    this->rowPositions[this->rows] = 4096;
}

// client!mc.a (IB)[I
jvm::JArray<jint> TextureOpBrickwork::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint rowIdx = 0;
        jint y = 0;
        for (y = Texture::heightFractions[row] + this->scrollOffsetY; y < 0; y += 4096) {
        }
        while (y > 4096) {
            y -= 4096;
        }
        while (this->rows > rowIdx && y >= this->rowPositions[rowIdx]) {
            rowIdx++;
        }
        jint brickRow = rowIdx - 1;
        jint rowEnd = this->rowPositions[rowIdx];
        jboolean evenRow = (rowIdx & 0x1) == 0;
        jint rowStart = this->rowPositions[rowIdx - 1];
        if (rowStart + this->halfMortarSize < y && rowEnd - this->halfMortarSize > y) {
            for (jint col = 0; col < Texture::width; col++) {
                jint colIdx = 0;
                jint offset = evenRow ? this->columnOffset : -this->columnOffset;
                jint x = 0;
                for (x = Texture::widthFractions[col] + ((this->columnWidth * offset) >> 12); x < 0; x += 4096) {
                }
                while (x > 4096) {
                    x -= 4096;
                }
                while (this->columns > colIdx && x >= this->columnPositions[brickRow][colIdx]) {
                    colIdx++;
                }
                jint colEnd = this->columnPositions[brickRow][colIdx];
                jint brickCol = colIdx - 1;
                jint colStart = this->columnPositions[brickRow][brickCol];
                if (colStart + this->halfMortarSize < x && colEnd - this->halfMortarSize > x) {
                    output[col] = this->cellBrightness[brickRow][brickCol];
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
