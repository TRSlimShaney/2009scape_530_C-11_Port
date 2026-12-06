// rt4/VorbisResidue.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VorbisResidue.h"

#include "rt4/VorbisCodebook.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VorbisResidue ---------------------------------------------------------

// client!vb.<init> ()V
VorbisResidue::VorbisResidue() {
    this->type = VorbisSound::readBits(16);  // field initializer
    this->begin = VorbisSound::readBits(24);  // field initializer
    this->end = VorbisSound::readBits(24);  // field initializer
    this->partitionSize = VorbisSound::readBits(24) + 1;  // field initializer
    this->classifications = VorbisSound::readBits(6) + 1;  // field initializer
    this->classBook = VorbisSound::readBits(8);  // field initializer
    jvm::JArray<jint> cascades = jvm::JArray<jint>(this->classifications);
    jint i = 0;
    for (i = 0; i < this->classifications; i++) {
        jint highBits = 0;
        jint lowBits = VorbisSound::readBits(3);
        jboolean hasHighBits = VorbisSound::readBit() != 0;
        if (hasHighBits) {
            highBits = VorbisSound::readBits(5);
        }
        cascades[i] = (highBits << 3) | lowBits;
    }
    this->books = jvm::JArray<jint>(this->classifications * 8);
    for (i = 0; i < this->classifications * 8; i++) {
        this->books[i] = (cascades[i >> 3] & (jvm::ishl(0x1, (i & 0x7)))) == 0 ? -1 : VorbisSound::readBits(8);
    }
}

VorbisResidue::~VorbisResidue() {
}

// client!vb.a ([FIZ)V
void VorbisResidue::synthesize(jvm::JArray<jfloat> output, jint size, jboolean doNotDecode) {
    jint i = 0;
    for (i = 0; i < size; i++) {
        output[i] = 0.0f;
    }
    if (doNotDecode) {
        return;
    }
    i = VorbisSound::codebooks[this->classBook]->dimensions;
    jint residueSize = this->end - this->begin;
    jint partitionCount = jvm::idiv(residueSize, this->partitionSize);
    jvm::JArray<jint> classificationData = jvm::JArray<jint>(partitionCount);
    for (jint pass = 0; pass < 8; pass++) {
        jint partitionIdx = 0;
        while (partitionIdx < partitionCount) {
            jint codeword = 0;
            jint j = 0;
            if (pass == 0) {
                codeword = VorbisSound::codebooks[this->classBook]->decodeScalar();
                for (j = i - 1; j >= 0; j--) {
                    if (partitionIdx + j < partitionCount) {
                        classificationData[partitionIdx + j] = jvm::irem(codeword, this->classifications);
                    }
                    codeword = jvm::idiv(codeword, this->classifications);
                }
            }
            for (codeword = 0; codeword < i; codeword++) {
                j = classificationData[partitionIdx];
                jint bookId = this->books[j * 8 + pass];
                if (bookId >= 0) {
                    jint offset = this->begin + partitionIdx * this->partitionSize;
                    jvm::Ref<VorbisCodebook> codebook = VorbisSound::codebooks[bookId];
                    jint k = 0;
                    if (this->type == 0) {
                        k = jvm::idiv(this->partitionSize, codebook->dimensions);
                        for (jint step = 0; step < k; step++) {
                            jvm::JArray<jfloat> vector = codebook->decodeVq();
                            for (jint dim = 0; dim < codebook->dimensions; dim++) {
                                output[offset + step + dim * k] += vector[dim];
                            }
                        }
                    } else {
                        k = 0;
                        while (k < this->partitionSize) {
                            jvm::JArray<jfloat> vector = codebook->decodeVq();
                            for (jint dim = 0; dim < codebook->dimensions; dim++) {
                                output[offset + k] += vector[dim];
                                k++;
                            }
                        }
                    }
                }
                partitionIdx++;
                if (partitionIdx >= partitionCount) {
                    break;
                }
            }
        }
    }
}


} // namespace rt4
