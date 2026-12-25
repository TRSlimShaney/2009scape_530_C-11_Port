#include "rt4/HuffmanCodec.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

HuffmanCodec::HuffmanCodec(jvm::JArray<int8_t> bits) {
    jvm::JArray<int> nextCodewords = jvm::JArray<int>(33);
    int symbols = bits.length();
    symbolTree = jvm::JArray<int>(8);
    codewords = jvm::JArray<int>(symbols);
    this->bits = bits;
    int nextNode = 0;
    for (int symbol = 0; symbol < symbols; symbol++) {
        int8_t codewordBits = bits[symbol];
        if (codewordBits != 0) {
            int bit = jvm::ishl(0x1, (32 - codewordBits));
            int codeword = nextCodewords[codewordBits];
            codewords[symbol] = codeword;
            int nextCodeword = 0;
            int i = 0;
            int parentCodeword = 0;
            int bitMask = 0;
            if ((codeword & bit) == 0) {
                for (i = codewordBits - 1; i >= 1; i--) {
                    parentCodeword = nextCodewords[i];
                    if (codeword != parentCodeword) {
                        break;
                    }
                    bitMask = jvm::ishl(0x1, (32 - i));
                    if ((parentCodeword & bitMask) != 0) {
                        nextCodewords[i] = nextCodewords[i - 1];
                        break;
                    }
                    nextCodewords[i] = bitMask | parentCodeword;
                }
                nextCodeword = codeword | bit;
            } else {
                nextCodeword = nextCodewords[codewordBits - 1];
            }
            nextCodewords[codewordBits] = nextCodeword;
            for (i = codewordBits + 1; i <= 32; i++) {
                if (codeword == nextCodewords[i]) {
                    nextCodewords[i] = nextCodeword;
                }
            }
            i = 0;
            for (parentCodeword = 0; parentCodeword < codewordBits; parentCodeword++) {
                bitMask = jvm::iushr(INT32_MIN, parentCodeword);
                if ((codeword & bitMask) == 0) {
                    i++;
                } else {
                    if (symbolTree[i] == 0) {
                        symbolTree[i] = nextNode;
                    }
                    i = symbolTree[i];
                }
                if (symbolTree.length() <= i) {
                    jvm::JArray<int> newTree = jvm::JArray<int>(symbolTree.length() * 2);
                    for (int k = 0; k < symbolTree.length(); k++) {
                        newTree[k] = symbolTree[k];
                    }
                    symbolTree = newTree;
                }
            }
            symbolTree[i] = ~symbol;
            if (i >= nextNode) {
                nextNode = i + 1;
            }
        }
    }
}

HuffmanCodec::~HuffmanCodec() {
}

int HuffmanCodec::encode(int srcEnd, jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff) {
    int end = srcEnd;
    int carry = 0;
    int bitPos = destOff << 3;
    while (end > srcOff) {
        int value = src[srcOff] & 0xFF;
        int codeword = codewords[value];
        int8_t codeLen = bits[value];
        if (codeLen == 0) {
            throw jvm::RuntimeException(jvm::String("No codeword for data value ") + jvm::str(value));
        }
        int bytePos = bitPos >> 3;
        int bitShift = bitPos & 0x7;
        bitPos += codeLen;
        int endBytePos = bytePos + ((bitShift + codeLen - 1) >> 3);
        carry &= -bitShift >> 31;
        int shift = bitShift + 24;
        dest[bytePos] = (int8_t)(carry |= jvm::iushr(codeword, shift));
        if (bytePos < endBytePos) {
            bytePos++;
            bitShift = shift - 8;
            dest[bytePos] = (int8_t)(carry = jvm::iushr(codeword, bitShift));
            if (bytePos < endBytePos) {
                bitShift -= 8;
                bytePos++;
                dest[bytePos] = (int8_t)(carry = jvm::iushr(codeword, bitShift));
                if (endBytePos > bytePos) {
                    bitShift -= 8;
                    bytePos++;
                    dest[bytePos] = (int8_t)(carry = jvm::iushr(codeword, bitShift));
                    if (endBytePos > bytePos) {
                        bytePos++;
                        bitShift -= 8;
                        dest[bytePos] = (int8_t)(carry = jvm::ishl(codeword, -bitShift));
                    }
                }
            }
        }
        srcOff++;
    }
    return ((bitPos + 7) >> 3) - destOff;
}

int HuffmanCodec::decode(int destOff, int count, jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff) {
    if (count == 0) {
        return 0;
    }
    int node = 0;
    int destEnd = count;
    int srcPos = srcOff;
    while (true) {
        int8_t bits = src[srcPos];
        if (bits < 0) {
            node = symbolTree[node];
        } else {
            node++;
        }
        int sym0 = 0;
        if ((sym0 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym0);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x40) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym1 = 0;
        if ((sym1 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym1);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x20) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym2 = 0;
        if ((sym2 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym2);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x10) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym3 = 0;
        if ((sym3 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym3);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x8) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym4 = 0;
        if ((sym4 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym4);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x4) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym5 = 0;
        if ((sym5 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym5);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x2) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym6 = 0;
        if ((sym6 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym6);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x1) == 0) {
            node++;
        } else {
            node = symbolTree[node];
        }
        int sym7 = 0;
        if ((sym7 = symbolTree[node]) < 0) {
            dest[destOff++] = (int8_t)(~sym7);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        srcPos++;
    }
    return srcPos + 1 - srcOff;
}

} // namespace rt4
