#include "rt4/VorbisResidue.h"

#include "rt4/VorbisCodebook.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VorbisResidue::VorbisResidue() {
    type = VorbisSound::readBits(16);
    begin = VorbisSound::readBits(24);
    end = VorbisSound::readBits(24);
    partitionSize = VorbisSound::readBits(24) + 1;
    classifications = VorbisSound::readBits(6) + 1;
    classBook = VorbisSound::readBits(8);
    jvm::JArray<int> cascades = jvm::JArray<int>(classifications);
    int i = 0;
    for (i = 0; i < classifications; i++) {
        int highBits = 0;
        int lowBits = VorbisSound::readBits(3);
        bool hasHighBits = VorbisSound::readBit() != 0;
        if (hasHighBits) {
            highBits = VorbisSound::readBits(5);
        }
        cascades[i] = (highBits << 3) | lowBits;
    }
    books = jvm::JArray<int>(classifications * 8);
    for (i = 0; i < classifications * 8; i++) {
        books[i] = (cascades[i >> 3] & (jvm::ishl(0x1, (i & 0x7)))) == 0 ? -1 : VorbisSound::readBits(8);
    }
}

VorbisResidue::~VorbisResidue() {
}

void VorbisResidue::synthesize(jvm::JArray<float> output, int size, bool doNotDecode) {
    int i = 0;
    for (i = 0; i < size; i++) {
        output[i] = 0.0f;
    }
    if (doNotDecode) {
        return;
    }
    i = VorbisSound::codebooks[classBook]->dimensions;
    int residueSize = end - begin;
    int partitionCount = jvm::idiv(residueSize, partitionSize);
    jvm::JArray<int> classificationData = jvm::JArray<int>(partitionCount);
    for (int pass = 0; pass < 8; pass++) {
        int partitionIdx = 0;
        while (partitionIdx < partitionCount) {
            int codeword = 0;
            int j = 0;
            if (pass == 0) {
                codeword = VorbisSound::codebooks[classBook]->decodeScalar();
                for (j = i - 1; j >= 0; j--) {
                    if (partitionIdx + j < partitionCount) {
                        classificationData[partitionIdx + j] = jvm::irem(codeword, classifications);
                    }
                    codeword = jvm::idiv(codeword, classifications);
                }
            }
            for (codeword = 0; codeword < i; codeword++) {
                j = classificationData[partitionIdx];
                int bookId = books[j * 8 + pass];
                if (bookId >= 0) {
                    int offset = begin + partitionIdx * partitionSize;
                    jvm::Ref<VorbisCodebook> codebook = VorbisSound::codebooks[bookId];
                    int k = 0;
                    if (type == 0) {
                        k = jvm::idiv(partitionSize, codebook->dimensions);
                        for (int step = 0; step < k; step++) {
                            jvm::JArray<float> vector = codebook->decodeVq();
                            for (int dim = 0; dim < codebook->dimensions; dim++) {
                                output[offset + step + dim * k] += vector[dim];
                            }
                        }
                    } else {
                        k = 0;
                        while (k < partitionSize) {
                            jvm::JArray<float> vector = codebook->decodeVq();
                            for (int dim = 0; dim < codebook->dimensions; dim++) {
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
