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

TextureOpBarkPattern::TextureOpBarkPattern() : TextureOp(0, true) {
}

TextureOpBarkPattern::~TextureOpBarkPattern() {
}

void TextureOpBarkPattern::postDecode() {
}

jvm::JArray<int> TextureOpBarkPattern::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (!monochromeImageCache->invalid) {
        return output;
    }
    jvm::JArray<jvm::JArray<int> > allRows = monochromeImageCache->getAll();
    int curX = 0;
    int prevRowOffset = 0;
    int rowDelta = 0;
    int rowOffset = 0;
    int prevBandIdx = 0;
    bool lastRow = true;
    bool firstRow = true;
    int prevBandCount = 0;
    int curBandIdx = 0;
    int minW = (Texture::width * minWidth) >> 12;
    int maxW = (Texture::width * maxWidth) >> 12;
    int maxH = (maxHeight * Texture::height) >> 12;
    int minH = (Texture::height * minHeight) >> 12;
    if (maxH <= 1) {
        return allRows[row];
    }
    int maxBands = jvm::idiv(Texture::width, minW) + 1;
    cornerSize = (Texture::width / 8 * roundness) >> 12;
    jvm::JArray<jvm::JArray<int> > prevBands = jvm::newArray2D<int>(maxBands, 3);
    jvm::JArray<jvm::JArray<int> > curBands = jvm::newArray2D<int>(maxBands, 3);
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)seed);
    while (true) {
        while (true) {
            int width = minW + RandomUtils::nextInt(maxW - minW, rng);
            int height = RandomUtils::nextInt(maxH - minH, rng) + minH;
            int endX = curX + width;
            if (Texture::width < endX) {
                endX = Texture::width;
                width = Texture::width - curX;
            }
            int startY = 0;
            int spanCount = 0;
            if (firstRow) {
                startY = 0;
            } else {
                int scanIdx = prevBandIdx;
                jvm::JArray<int> band = prevBands[prevBandIdx];
                startY = band[2];
                spanCount = 0;
                int wrappedEnd = rowDelta + endX;
                if (wrappedEnd < 0) {
                    wrappedEnd += Texture::width;
                }
                if (Texture::width < wrappedEnd) {
                    wrappedEnd -= Texture::width;
                }
                while (true) {
                    jvm::JArray<int> scanBand = prevBands[scanIdx];
                    if (wrappedEnd >= scanBand[0] && scanBand[1] >= wrappedEnd) {
                        if (prevBandIdx != scanIdx) {
                            int wrappedStart = rowDelta + curX;
                            if (wrappedStart < 0) {
                                wrappedStart += Texture::width;
                            }
                            if (wrappedStart > Texture::width) {
                                wrappedStart -= Texture::width;
                            }
                            int j = 0;
                            jvm::JArray<int> gapBand;
                            for (j = 1; j <= spanCount; j++) {
                                gapBand = prevBands[jvm::irem((prevBandIdx + j), prevBandCount)];
                                startY = std::max<int>(startY, gapBand[2]);
                            }
                            for (j = 0; j <= spanCount; j++) {
                                gapBand = prevBands[jvm::irem((prevBandIdx + j), prevBandCount)];
                                int gapY = gapBand[2];
                                if (gapY != startY) {
                                    int gapStart = gapBand[0];
                                    int gapEnd = gapBand[1];
                                    int fillStart = 0;
                                    int fillEnd = 0;
                                    if (wrappedEnd > wrappedStart) {
                                        fillStart = std::max<int>(wrappedStart, gapStart);
                                        fillEnd = std::min<int>(wrappedEnd, gapEnd);
                                    } else if (gapStart == 0) {
                                        fillEnd = std::min<int>(wrappedEnd, gapEnd);
                                        fillStart = 0;
                                    } else {
                                        fillStart = std::max<int>(wrappedStart, gapStart);
                                        fillEnd = Texture::width;
                                    }
                                    renderBranch(gapY, rng, prevRowOffset + fillStart, -fillStart + fillEnd, startY - gapY, allRows);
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
            jvm::JArray<int> entry;
            if (endX == Texture::width) {
                renderBranch(startY, rng, rowOffset + curX, width, height, allRows);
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
                jvm::JArray<jvm::JArray<int> > tmp = prevBands;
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
                    jvm::JArray<int> prevEntry = prevBands[prevBandIdx];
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
                renderBranch(startY, rng, curX + rowOffset, width, height, allRows);
                curX = endX;
            }
        }
    }
}

void TextureOpBarkPattern::renderBranch(int startY, jvm::Ref<jvm::JRandom> rng, int x, int width, int height, jvm::JArray<jvm::JArray<int> > allRows) {
    int brightness = brightnessVariation > 0 ? 4096 - RandomUtils::nextInt(brightnessVariation, rng) : 4096;
    int cornerVariation = (roundnessVariation * cornerSize) >> 12;
    int corner = cornerSize - (cornerVariation > 0 ? RandomUtils::nextInt(cornerVariation, rng) : 0);
    if (Texture::width <= x) {
        x -= Texture::width;
    }
    int i = 0;
    int j = 0;
    if (corner > 0) {
        if ((height <= 0) || (width <= 0)) {
            return;
        }
        i = width / 2;
        j = height / 2;
        int cornerW = i < corner ? i : corner;
        int cornerH = j >= corner ? corner : j;
        int innerWidth = width - cornerW * 2;
        int innerX = cornerW + x;
        for (int row = 0; row < height; row++) {
            jvm::JArray<int> rowData = allRows[startY + row];
            int fade = 0;
            int col = 0;
            int colFade = 0;
            if (row < cornerH) {
                fade = jvm::idiv(row * brightness, cornerH);
                if (cornerMode == 0) {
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
                    int edgeFade = 0;
                    if (cornerMode == 0) {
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
            jvm::JArray<int> rowData = allRows[j + startY];
            ArrayUtils::fill(rowData, x, i, brightness);
            ArrayUtils::fill(rowData, 0, width - i, brightness);
        }
    }
}

void TextureOpBarkPattern::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        seed = buf->g1();
    } else if (opcode == 1) {
        minWidth = buf->g2();
    } else if (opcode == 2) {
        maxWidth = buf->g2();
    } else if (opcode == 3) {
        minHeight = buf->g2();
    } else if (opcode == 4) {
        maxHeight = buf->g2();
    } else if (opcode == 5) {
        roundness = buf->g2();
    } else if (opcode == 6) {
        cornerMode = buf->g1();
    } else if (opcode == 7) {
        roundnessVariation = buf->g2();
    } else if (opcode == 8) {
        brightnessVariation = buf->g2();
    }
}

} // namespace rt4
