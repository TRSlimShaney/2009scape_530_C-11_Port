#include "rt4/TextureOpVoronoi.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/ByteArrayNodeSecondary.h"
#include "rt4/ColorImageCache.h"
#include "rt4/LruHashTable.h"
#include "rt4/RandomUtils.h"
#include "rt4/SecondaryNode.h"
#include "rt4/Texture.h"
#include "rt4/TextureOp.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LruHashTable> TextureOpVoronoi::permutationTableCache;
int TextureOpVoronoi::fourthNearest;
int TextureOpVoronoi::thirdNearest;
int TextureOpVoronoi::nearestDistance;
int TextureOpVoronoi::secondNearest;

TextureOpVoronoi::TextureOpVoronoi() : TextureOp(0, true) {
    permutationTable = jvm::JArray<int8_t>(512);
    cellOffsets = jvm::JArray<int16_t>(512);
}

TextureOpVoronoi::~TextureOpVoronoi() {
}

jvm::JArray<int8_t> TextureOpVoronoi::getPermutationTable(int seed) {
    jvm::Ref<ByteArrayNodeSecondary> cached = jvm::jcast<ByteArrayNodeSecondary>(permutationTableCache->get((int64_t)seed));
    if (cached == nullptr) {
        jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)seed);
        jvm::JArray<int8_t> table = jvm::JArray<int8_t>(512);
        int i = 0;
        for (i = 0; i < 255; i++) {
            table[i] = (int8_t)i;
        }
        for (i = 0; i < 255; i++) {
            int remaining = 255 - i;
            int swapIdx = RandomUtils::nextInt(remaining, rng);
            int8_t tmp = table[swapIdx];
            table[swapIdx] = table[remaining];
            table[remaining] = table[511 - i] = tmp;
        }
        cached = jvm::jnew<ByteArrayNodeSecondary>(table);
        permutationTableCache->put(cached, (int64_t)seed);
    }
    return cached->value;
}

void TextureOpVoronoi::initRandomOffsets() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)seed);
    cellOffsets = jvm::JArray<int16_t>(512);
    if (jitter > 0) {
        for (int i = 0; i < 512; i++) {
            cellOffsets[i] = (int16_t)RandomUtils::nextInt(jitter, rng);
        }
    }
}

void TextureOpVoronoi::postDecode() {
    permutationTable = getPermutationTable(seed);
    initRandomOffsets();
}

jvm::JArray<int> TextureOpVoronoi::getMonochromeOutput(int row) {
    jvm::JArray<int> output = monochromeImageCache->get(row);
    if (monochromeImageCache->invalid) {
        int scaledY = cellCountY * Texture::heightFractions[row] + 2048;
        int cellY = scaledY >> 12;
        int cellYMax = cellY + 1;
        for (int col = 0; col < Texture::width; col++) {
            fourthNearest = 2147483647;
            thirdNearest = 2147483647;
            secondNearest = 2147483647;
            nearestDistance = 2147483647;
            int scaledX = cellCountX * Texture::widthFractions[col] + 2048;
            int cellX = scaledX >> 12;
            int cellXMax = cellX + 1;
            int type = 0;
            for (int cy = cellY - 1; cy <= cellYMax; cy++) {
                int permY = permutationTable[(cellCountY <= cy ? cy - cellCountY : cy) & 0xFF] & 0xFF;
                for (int cx = cellX - 1; cx <= cellXMax; cx++) {
                    int permIdx = (permutationTable[((cellCountX <= cx ? cx - cellCountX : cx) + permY) & 0xFF] & 0xFF) * 2;
                    int negCellX = -(cx << 12);
                    int permIdxY = permIdx + 1;
                    int dx = negCellX + scaledX - cellOffsets[permIdx];
                    int dy = scaledY - cellOffsets[permIdxY] - (cy << 12);
                    type = distanceMetric;
                    int dist = 0;
                    if (type == 1) {
                        dist = (dy * dy + dx * dx) >> 12;
                    } else if (type == 3) {
                        dx = dx < 0 ? -dx : dx;
                        dy = dy >= 0 ? dy : -dy;
                        dist = dy >= dx ? dy : dx;
                    } else if (type == 4) {
                        dx = jvm::d2i((std::sqrt((double)((float)(dx < 0 ? -dx : dx) / 4096.0f)) * 4096.0));
                        dy = jvm::d2i((std::sqrt((double)((float)(dy >= 0 ? dy : -dy) / 4096.0f)) * 4096.0));
                        dist = dy + dx;
                        dist = (dist * dist) >> 12;
                    } else if (type == 5) {
                        dx *= dx;
                        dy *= dy;
                        dist = jvm::d2i((std::sqrt(std::sqrt((double)((float)(dy + dx) / 1.6777216E7f))) * 4096.0));
                    } else if (type == 2) {
                        dist = (dx >= 0 ? dx : -dx) + (dy < 0 ? -dy : dy);
                    } else {
                        dist = jvm::d2i((std::sqrt((double)((float)(dy * dy + dx * dx) / 1.6777216E7f)) * 4096.0));
                    }
                    if (dist < nearestDistance) {
                        fourthNearest = thirdNearest;
                        thirdNearest = secondNearest;
                        secondNearest = nearestDistance;
                        nearestDistance = dist;
                    } else if (dist < secondNearest) {
                        fourthNearest = thirdNearest;
                        thirdNearest = secondNearest;
                        secondNearest = dist;
                    } else if (thirdNearest > dist) {
                        fourthNearest = thirdNearest;
                        thirdNearest = dist;
                    } else if (dist < fourthNearest) {
                        fourthNearest = dist;
                    }
                }
            }
            type = outputType;
            if (type == 0) {
                output[col] = nearestDistance;
            } else if (type == 1) {
                output[col] = secondNearest;
            } else if (type == 3) {
                output[col] = thirdNearest;
            } else if (type == 4) {
                output[col] = fourthNearest;
            } else if (type == 2) {
                output[col] = secondNearest - nearestDistance;
            }
        }
    }
    return output;
}

void TextureOpVoronoi::decode(int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        cellCountX = cellCountY = buf->g1();
    } else if (opcode == 1) {
        seed = buf->g1();
    } else if (opcode == 2) {
        jitter = buf->g2();
    } else if (opcode == 3) {
        outputType = buf->g1();
    } else if (opcode == 4) {
        distanceMetric = buf->g1();
    } else if (opcode == 5) {
        cellCountX = buf->g1();
    } else if (opcode == 6) {
        cellCountY = buf->g1();
    }
}

// static initializers, in Java's textual order
void TextureOpVoronoi::clinit() {
    permutationTableCache = jvm::jnew<LruHashTable>(16);
}

} // namespace rt4
