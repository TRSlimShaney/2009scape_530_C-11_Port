// rt4/TextureOpVoronoi.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- TextureOpVoronoi ------------------------------------------------------

jvm::Ref<LruHashTable> TextureOpVoronoi::permutationTableCache;
jint TextureOpVoronoi::fourthNearest;
jint TextureOpVoronoi::thirdNearest;
jint TextureOpVoronoi::nearestDistance;
jint TextureOpVoronoi::secondNearest;

// client!hm.<init> ()V
TextureOpVoronoi::TextureOpVoronoi() : TextureOp(0, true) {
    this->permutationTable = jvm::JArray<jbyte>(512);  // field initializer
    this->cellOffsets = jvm::JArray<jshort>(512);  // field initializer
}

TextureOpVoronoi::~TextureOpVoronoi() {
}

// client!ha.a (II)[B
jvm::JArray<jbyte> TextureOpVoronoi::getPermutationTable(jint seed) {
    jvm::Ref<ByteArrayNodeSecondary> cached = jvm::jcast<ByteArrayNodeSecondary>(TextureOpVoronoi::permutationTableCache->get((jlong)seed));
    if (cached == nullptr) {
        jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)seed);
        jvm::JArray<jbyte> table = jvm::JArray<jbyte>(512);
        jint i = 0;
        for (i = 0; i < 255; i++) {
            table[i] = (jbyte)i;
        }
        for (i = 0; i < 255; i++) {
            jint remaining = 255 - i;
            jint swapIdx = RandomUtils::nextInt(remaining, rng);
            jbyte tmp = table[swapIdx];
            table[swapIdx] = table[remaining];
            table[remaining] = table[511 - i] = tmp;
        }
        cached = jvm::jnew<ByteArrayNodeSecondary>(table);
        TextureOpVoronoi::permutationTableCache->put(cached, (jlong)seed);
    }
    return cached->value;
}

// client!hm.f (B)V
void TextureOpVoronoi::initRandomOffsets() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)this->seed);
    this->cellOffsets = jvm::JArray<jshort>(512);
    if (this->jitter > 0) {
        for (jint i = 0; i < 512; i++) {
            this->cellOffsets[i] = (jshort)RandomUtils::nextInt(this->jitter, rng);
        }
    }
}

// client!hm.e (I)V
void TextureOpVoronoi::postDecode() {
    this->permutationTable = TextureOpVoronoi::getPermutationTable(this->seed);
    this->initRandomOffsets();
}

// client!hm.a (IB)[I
jvm::JArray<jint> TextureOpVoronoi::getMonochromeOutput(jint row) {
    jvm::JArray<jint> output = this->monochromeImageCache->get(row);
    if (this->monochromeImageCache->invalid) {
        jint scaledY = this->cellCountY * Texture::heightFractions[row] + 2048;
        jint cellY = scaledY >> 12;
        jint cellYMax = cellY + 1;
        for (jint col = 0; col < Texture::width; col++) {
            TextureOpVoronoi::fourthNearest = 2147483647;
            TextureOpVoronoi::thirdNearest = 2147483647;
            TextureOpVoronoi::secondNearest = 2147483647;
            TextureOpVoronoi::nearestDistance = 2147483647;
            jint scaledX = this->cellCountX * Texture::widthFractions[col] + 2048;
            jint cellX = scaledX >> 12;
            jint cellXMax = cellX + 1;
            jint type = 0;
            for (jint cy = cellY - 1; cy <= cellYMax; cy++) {
                jint permY = this->permutationTable[(this->cellCountY <= cy ? cy - this->cellCountY : cy) & 0xFF] & 0xFF;
                for (jint cx = cellX - 1; cx <= cellXMax; cx++) {
                    jint permIdx = (this->permutationTable[((this->cellCountX <= cx ? cx - this->cellCountX : cx) + permY) & 0xFF] & 0xFF) * 2;
                    jint negCellX = -(cx << 12);
                    jint permIdxY = permIdx + 1;
                    jint dx = negCellX + scaledX - this->cellOffsets[permIdx];
                    jint dy = scaledY - this->cellOffsets[permIdxY] - (cy << 12);
                    type = this->distanceMetric;
                    jint dist = 0;
                    if (type == 1) {
                        dist = (dy * dy + dx * dx) >> 12;
                    } else if (type == 3) {
                        dx = dx < 0 ? -dx : dx;
                        dy = dy >= 0 ? dy : -dy;
                        dist = dy >= dx ? dy : dx;
                    } else if (type == 4) {
                        dx = jvm::d2i((std::sqrt((jdouble)((jfloat)(dx < 0 ? -dx : dx) / 4096.0f)) * 4096.0));
                        dy = jvm::d2i((std::sqrt((jdouble)((jfloat)(dy >= 0 ? dy : -dy) / 4096.0f)) * 4096.0));
                        dist = dy + dx;
                        dist = (dist * dist) >> 12;
                    } else if (type == 5) {
                        dx *= dx;
                        dy *= dy;
                        dist = jvm::d2i((std::sqrt(std::sqrt((jdouble)((jfloat)(dy + dx) / 1.6777216E7f))) * 4096.0));
                    } else if (type == 2) {
                        dist = (dx >= 0 ? dx : -dx) + (dy < 0 ? -dy : dy);
                    } else {
                        dist = jvm::d2i((std::sqrt((jdouble)((jfloat)(dy * dy + dx * dx) / 1.6777216E7f)) * 4096.0));
                    }
                    if (dist < TextureOpVoronoi::nearestDistance) {
                        TextureOpVoronoi::fourthNearest = TextureOpVoronoi::thirdNearest;
                        TextureOpVoronoi::thirdNearest = TextureOpVoronoi::secondNearest;
                        TextureOpVoronoi::secondNearest = TextureOpVoronoi::nearestDistance;
                        TextureOpVoronoi::nearestDistance = dist;
                    } else if (dist < TextureOpVoronoi::secondNearest) {
                        TextureOpVoronoi::fourthNearest = TextureOpVoronoi::thirdNearest;
                        TextureOpVoronoi::thirdNearest = TextureOpVoronoi::secondNearest;
                        TextureOpVoronoi::secondNearest = dist;
                    } else if (TextureOpVoronoi::thirdNearest > dist) {
                        TextureOpVoronoi::fourthNearest = TextureOpVoronoi::thirdNearest;
                        TextureOpVoronoi::thirdNearest = dist;
                    } else if (dist < TextureOpVoronoi::fourthNearest) {
                        TextureOpVoronoi::fourthNearest = dist;
                    }
                }
            }
            type = this->outputType;
            if (type == 0) {
                output[col] = TextureOpVoronoi::nearestDistance;
            } else if (type == 1) {
                output[col] = TextureOpVoronoi::secondNearest;
            } else if (type == 3) {
                output[col] = TextureOpVoronoi::thirdNearest;
            } else if (type == 4) {
                output[col] = TextureOpVoronoi::fourthNearest;
            } else if (type == 2) {
                output[col] = TextureOpVoronoi::secondNearest - TextureOpVoronoi::nearestDistance;
            }
        }
    }
    return output;
}

// client!hm.a (ILclient!wa;Z)V
void TextureOpVoronoi::decode(jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 0) {
        this->cellCountX = this->cellCountY = buf->g1();
    } else if (opcode == 1) {
        this->seed = buf->g1();
    } else if (opcode == 2) {
        this->jitter = buf->g2();
    } else if (opcode == 3) {
        this->outputType = buf->g1();
    } else if (opcode == 4) {
        this->distanceMetric = buf->g1();
    } else if (opcode == 5) {
        this->cellCountX = buf->g1();
    } else if (opcode == 6) {
        this->cellCountY = buf->g1();
    }
}

// static initializers, in Java's textual order
void TextureOpVoronoi::clinit() {
    permutationTableCache = jvm::jnew<LruHashTable>(16);
}


} // namespace rt4
