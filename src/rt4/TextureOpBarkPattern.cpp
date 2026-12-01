// rt4/TextureOpBarkPattern.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/TextureOpBarkPattern.h"

#include <algorithm>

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

// ---- TextureOpBarkPattern --------------------------------------------------

// client!ol.<init> ()V
TextureOpBarkPattern::TextureOpBarkPattern() : TextureOp(0, true) {
}

TextureOpBarkPattern::~TextureOpBarkPattern() {
}

// client!ol.e (I)V
void TextureOpBarkPattern::postDecode() {
}

// client!ol.a (IB)[I
jvm::JArray<jint> TextureOpBarkPattern::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (!this->monochromeImageCache->invalid) {
        return output;
    }
    jvm::JArray<jvm::JArray<jint> > allRows = this->monochromeImageCache->getAll();
    jint curX = 0;
    jint prevRowOffset = 0;
    jint rowDelta = 0;
    jint rowOffset = 0;
    jint prevBandIdx = 0;
    jboolean lastRow = true;
    jboolean firstRow = true;
    jint prevBandCount = 0;
    jint curBandIdx = 0;
    jint minW = (Texture::width * this->minWidth) >> 12;
    jint maxW = (Texture::width * this->maxWidth) >> 12;
    jint maxH = (this->maxHeight * Texture::height) >> 12;
    jint minH = (Texture::height * this->minHeight) >> 12;
    if (maxH <= 1) {
        return allRows[row];
    }
    jint maxBands = jvm::idiv(Texture::width, minW) + 1;
    this->cornerSize = (Texture::width / 8 * this->roundness) >> 12;
    jvm::JArray<jvm::JArray<jint> > prevBands = jvm::newArray2D<jint>(maxBands, 3);
    jvm::JArray<jvm::JArray<jint> > curBands = jvm::newArray2D<jint>(maxBands, 3);
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)this->seed);
    while (true) {
        while (true) {
            jint width = minW + RandomUtils::nextInt(maxW - minW, rng);
            jint height = RandomUtils::nextInt(maxH - minH, rng) + minH;
            jint endX = curX + width;
            if (Texture::width < endX) {
                endX = Texture::width;
                width = Texture::width - curX;
            }
            jint startY = 0;
            jint spanCount = 0;
            if (firstRow) {
                startY = 0;
            } else {
                jint scanIdx = prevBandIdx;
                jvm::JArray<jint> band = prevBands[prevBandIdx];
                startY = band[2];
                spanCount = 0;
                jint wrappedEnd = rowDelta + endX;
                if (wrappedEnd < 0) {
                    wrappedEnd += Texture::width;
                }
                if (Texture::width < wrappedEnd) {
                    wrappedEnd -= Texture::width;
                }
                while (true) {
                    jvm::JArray<jint> scanBand = prevBands[scanIdx];
                    if (wrappedEnd >= scanBand[0] && scanBand[1] >= wrappedEnd) {
                        if (prevBandIdx != scanIdx) {
                            jint wrappedStart = rowDelta + curX;
                            if (wrappedStart < 0) {
                                wrappedStart += Texture::width;
                            }
                            if (wrappedStart > Texture::width) {
                                wrappedStart -= Texture::width;
                            }
                            jint j = 0;
                            jvm::JArray<jint> gapBand;
                            for (j = 1; j <= spanCount; j++) {
                                gapBand = prevBands[jvm::irem((prevBandIdx + j), prevBandCount)];
                                startY = std::max<jint>(startY, gapBand[2]);
                            }
                            for (j = 0; j <= spanCount; j++) {
                                gapBand = prevBands[jvm::irem((prevBandIdx + j), prevBandCount)];
                                jint gapY = gapBand[2];
                                if (gapY != startY) {
                                    jint gapStart = gapBand[0];
                                    jint gapEnd = gapBand[1];
                                    jint fillStart = 0;
                                    jint fillEnd = 0;
                                    if (wrappedEnd > wrappedStart) {
                                        fillStart = std::max<jint>(wrappedStart, gapStart);
                                        fillEnd = std::min<jint>(wrappedEnd, gapEnd);
                                    } else if (gapStart == 0) {
                                        fillEnd = std::min<jint>(wrappedEnd, gapEnd);
                                        fillStart = 0;
                                    } else {
                                        fillStart = std::max<jint>(wrappedStart, gapStart);
                                        fillEnd = Texture::width;
                                    }
                                    this->renderBranch(gapY, rng, prevRowOffset + fillStart, -fillStart + fillEnd, startY - gapY, allRows);
                                }
                            }
                        }
                        prevBandIdx = scanIdx;
                        break;
                    }
                    spanCount++;
                    scanIdx++;
                    if (scanIdx >= prevBandCount) {
                        scanIdx = 0;
                    }
                }
            }
            if (Texture::height >= startY + height) {
                lastRow = false;
            } else {
                height = Texture::height - startY;
            }
            jvm::JArray<jint> entry;
            if (endX == Texture::width) {
                this->renderBranch(startY, rng, rowOffset + curX, width, height, allRows);
                if (lastRow) {
                    return output;
                }
                lastRow = true;
                prevRowOffset = rowOffset;
                firstRow = false;
                entry = curBands[curBandIdx++];
                entry[0] = curX;
                prevBandIdx = 0;
                prevBandCount = curBandIdx;
                curBandIdx = 0;
                entry[2] = height + startY;
                entry[1] = endX;
                rowOffset = RandomUtils::nextInt(Texture::width, rng);
                rowDelta = rowOffset - prevRowOffset;
                jvm::JArray<jvm::JArray<jint> > tmp = prevBands;
                curX = 0;
                prevBands = curBands;
                spanCount = rowDelta;
                if (rowDelta < 0) {
                    spanCount = rowDelta + Texture::width;
                }
                curBands = tmp;
                if (Texture::width < spanCount) {
                    spanCount -= Texture::width;
                }
                while (true) {
                    jvm::JArray<jint> prevEntry = prevBands[prevBandIdx];
                    if (prevEntry[0] <= spanCount && prevEntry[1] >= spanCount) {
                        break;
                    }
                    prevBandIdx++;
                    if (prevBandCount <= prevBandIdx) {
                        prevBandIdx = 0;
                    }
                }
            } else {
                entry = curBands[curBandIdx++];
                entry[1] = endX;
                entry[2] = height + startY;
                entry[0] = curX;
                this->renderBranch(startY, rng, curX + rowOffset, width, height, allRows);
                curX = endX;
            }
        }
    }
}

// client!ol.a (ILjava/util/Random;IIBI[[I)V
void TextureOpBarkPattern::renderBranch(jint startY, jvm::Ref<jvm::JRandom> rng, jint x, jint width, jint height, jvm::JArray<jvm::JArray<jint> > allRows) {
    jint brightness = this->brightnessVariation > 0 ? 4096 - RandomUtils::nextInt(this->brightnessVariation, rng) : 4096;
    jint cornerVariation = (this->roundnessVariation * this->cornerSize) >> 12;
    jint corner = this->cornerSize - (cornerVariation > 0 ? RandomUtils::nextInt(cornerVariation, rng) : 0);
    if (Texture::width <= x) {
        x -= Texture::width;
    }
    jint i = 0;
    jint j = 0;
    if (corner > 0) {
        if ((height <= 0) || (width <= 0)) {
            return;
        }
        i = width / 2;
        j = height / 2;
        jint cornerW = i < corner ? i : corner;
        jint cornerH = j >= corner ? corner : j;
        jint innerWidth = width - cornerW * 2;
        jint innerX = cornerW + x;
        for (jint row = 0; row < height; row++) {
            jvm::JArray<jint> rowData = allRows[startY + row];
            jint fade = 0;
            jint col = 0;
            jint colFade = 0;
            if (row < cornerH) {
                fade = jvm::idiv(row * brightness, cornerH);
                if (this->cornerMode == 0) {
                    for (col = 0; col < cornerW; col++) {
                        colFade = jvm::idiv(col * brightness, cornerW);
                        rowData[Texture::widthMask & (col + x)] = rowData[(width + x - col - 1) & Texture::widthMask] = (colFade * fade) >> 12;
                    }
                } else {
                    for (col = 0; col < cornerW; col++) {
                        colFade = jvm::idiv(col * brightness, cornerW);
                        rowData[Texture::widthMask & (x + col)] = rowData[Texture::widthMask & (width + x - col - 1)] = fade <= colFade ? fade : colFade;
                    }
                }
                if (Texture::width >= innerWidth + innerX) {
                    ArrayUtils::fill(rowData, innerX, innerWidth, fade);
                } else {
                    col = Texture::width - innerX;
                    ArrayUtils::fill(rowData, innerX, col, fade);
                    ArrayUtils::fill(rowData, 0, innerWidth - col, fade);
                }
            } else {
                fade = height - row - 1;
                if (fade >= cornerH) {
                    for (col = 0; col < cornerW; col++) {
                        rowData[Texture::widthMask & (x + col)] = rowData[(x + width - col - 1) & Texture::widthMask] = jvm::idiv(brightness * col, cornerW);
                    }
                    if (innerX + innerWidth > Texture::width) {
                        col = Texture::width - innerX;
                        ArrayUtils::fill(rowData, innerX, col, brightness);
                        ArrayUtils::fill(rowData, 0, innerWidth - col, brightness);
                    } else {
                        ArrayUtils::fill(rowData, innerX, innerWidth, brightness);
                    }
                } else {
                    col = jvm::idiv(fade * brightness, cornerH);
                    jint edgeFade = 0;
                    if (this->cornerMode == 0) {
                        for (colFade = 0; colFade < cornerW; colFade++) {
                            edgeFade = jvm::idiv(brightness * colFade, cornerW);
                            rowData[Texture::widthMask & (x + colFade)] = rowData[Texture::widthMask & (x + width - colFade - 1)] = (edgeFade * col) >> 12;
                        }
                    } else {
                        for (colFade = 0; colFade < cornerW; colFade++) {
                            edgeFade = jvm::idiv(colFade * brightness, cornerW);
                            rowData[(x + colFade) & Texture::widthMask] = rowData[(width + x - colFade - 1) & Texture::widthMask] = col <= edgeFade ? col : edgeFade;
                        }
                    }
                    if (innerWidth + innerX > Texture::width) {
                        colFade = Texture::width - innerX;
                        ArrayUtils::fill(rowData, innerX, colFade, col);
                        ArrayUtils::fill(rowData, 0, innerWidth - colFade, col);
                    } else {
                        ArrayUtils::fill(rowData, innerX, innerWidth, col);
                    }
                }
            }
        }
    } else if (Texture::width >= x + width) {
        for (i = 0; i < height; i++) {
            ArrayUtils::fill(allRows[startY + i], x, width, brightness);
        }
    } else {
        i = Texture::width - x;
        for (j = 0; j < height; j++) {
            jvm::JArray<jint> rowData = allRows[j + startY];
            ArrayUtils::fill(rowData, x, i, brightness);
            ArrayUtils::fill(rowData, 0, width - i, brightness);
        }
    }
}

// client!ol.a (ILclient!wa;Z)V
void TextureOpBarkPattern::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->seed = buf->g1();
    } else if (opcode == 1) {
        this->minWidth = buf->g2();
    } else if (opcode == 2) {
        this->maxWidth = buf->g2();
    } else if (opcode == 3) {
        this->minHeight = buf->g2();
    } else if (opcode == 4) {
        this->maxHeight = buf->g2();
    } else if (opcode == 5) {
        this->roundness = buf->g2();
    } else if (opcode == 6) {
        this->cornerMode = buf->g1();
    } else if (opcode == 7) {
        this->roundnessVariation = buf->g2();
    } else if (opcode == 8) {
        this->brightnessVariation = buf->g2();
    }
}


} // namespace rt4
