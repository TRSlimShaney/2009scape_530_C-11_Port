#include "audio/VorbisResidue.h"

#include "audio/VorbisCodebook.h"
#include "audio/VorbisSound.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

VorbisResidue::VorbisResidue() {
    type = VorbisSound::readBits(16);
    begin = VorbisSound::readBits(24);
    end = VorbisSound::readBits(24);
    partitionSize = VorbisSound::readBits(24) + 1;
    classifications = VorbisSound::readBits(6) + 1;
    classBook = VorbisSound::readBits(8);
    Array<int> cascades = Array<int>(classifications);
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
    books = Array<int>(classifications * 8);
    for (i = 0; i < classifications * 8; i++) {
        books[i] = (cascades[i >> 3] & shl(0x1, i & 0x7)) == 0 ? -1 : VorbisSound::readBits(8);
    }
}

void VorbisResidue::synthesize(Array<float> output, int size, bool doNotDecode) {
    int i = 0;
    for (i = 0; i < size; i++) {
        output[i] = 0.0f;
    }
    if (doNotDecode) {
        return;
    }
    i = VorbisSound::codebooks[classBook]->dimensions;
    int residueSize = end - begin;
    int partitionCount = divide(residueSize, partitionSize);
    Array<int> classificationData = Array<int>(partitionCount);
    for (int pass = 0; pass < 8; pass++) {
        int partitionIdx = 0;
        while (partitionIdx < partitionCount) {
            int codeword = 0;
            int j = 0;
            if (pass == 0) {
                codeword = VorbisSound::codebooks[classBook]->decodeScalar();
                for (j = i - 1; j >= 0; j--) {
                    if (partitionIdx + j < partitionCount) {
                        classificationData[partitionIdx + j] = modulo(codeword, classifications);
                    }
                    codeword = divide(codeword, classifications);
                }
            }
            for (codeword = 0; codeword < i; codeword++) {
                j = classificationData[partitionIdx];
                int bookId = books[j * 8 + pass];
                if (bookId >= 0) {
                    int offset = begin + partitionIdx * partitionSize;
                    Ref<VorbisCodebook> codebook = VorbisSound::codebooks[bookId];
                    int k = 0;
                    if (type == 0) {
                        k = divide(partitionSize, codebook->dimensions);
                        for (int step = 0; step < k; step++) {
                            Array<float> vector = codebook->decodeVq();
                            for (int dim = 0; dim < codebook->dimensions; dim++) {
                                output[offset + step + dim * k] += vector[dim];
                            }
                        }
                    } else {
                        k = 0;
                        while (k < partitionSize) {
                            Array<float> vector = codebook->decodeVq();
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
