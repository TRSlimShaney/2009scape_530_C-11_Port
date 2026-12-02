// rt4/HuffmanCodec.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/HuffmanCodec.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- HuffmanCodec ----------------------------------------------------------

// client!fi.<init> ([B)V
HuffmanCodec::HuffmanCodec(jvm::JArray<jbyte> bits) {
    jvm::JArray<jint> nextCodewords = jvm::JArray<jint>(33);
    jint symbols = bits.length();
    this->symbolTree = jvm::JArray<jint>(8);
    this->codewords = jvm::JArray<jint>(symbols);
    this->bits = bits;
    jint nextNode = 0;
    for (jint symbol = 0; symbol < symbols; symbol++) {
        jbyte codewordBits = bits[symbol];
        if (codewordBits != 0) {
            jint bit = jvm::ishl(0x1, (32 - codewordBits));
            jint codeword = nextCodewords[codewordBits];
            this->codewords[symbol] = codeword;
            jint nextCodeword = 0;
            jint i = 0;
            jint parentCodeword = 0;
            jint bitMask = 0;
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
                bitMask = jvm::iushr(JINT_MIN, parentCodeword);
                if ((codeword & bitMask) == 0) {
                    i++;
                } else {
                    if (this->symbolTree[i] == 0) {
                        this->symbolTree[i] = nextNode;
                    }
                    i = this->symbolTree[i];
                }
                if (this->symbolTree.length() <= i) {
                    jvm::JArray<jint> newTree = jvm::JArray<jint>(this->symbolTree.length() * 2);
                    for (jint k = 0; k < this->symbolTree.length(); k++) {
                        newTree[k] = this->symbolTree[k];
                    }
                    this->symbolTree = newTree;
                }
            }
            this->symbolTree[i] = ~symbol;
            if (i >= nextNode) {
                nextNode = i + 1;
            }
        }
    }
}

HuffmanCodec::~HuffmanCodec() {
}

// client!fi.a (II[B[BII)I
jint HuffmanCodec::encode(jint srcEnd, jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff, jint destOff) {
    jint end = srcEnd;
    jint carry = 0;
    jint bitPos = destOff << 3;
    while (end > srcOff) {
        jint value = src[srcOff] & 0xFF;
        jint codeword = this->codewords[value];
        jbyte codeLen = this->bits[value];
        if (codeLen == 0) {
            throw jvm::RuntimeException(jvm::String("No codeword for data value ") + jvm::str(value));
        }
        jint bytePos = bitPos >> 3;
        jint bitShift = bitPos & 0x7;
        bitPos += codeLen;
        jint endBytePos = bytePos + ((bitShift + codeLen - 1) >> 3);
        carry &= -bitShift >> 31;
        jint shift = bitShift + 24;
        dest[bytePos] = (jbyte)(carry |= jvm::iushr(codeword, shift));
        if (bytePos < endBytePos) {
            bytePos++;
            bitShift = shift - 8;
            dest[bytePos] = (jbyte)(carry = jvm::iushr(codeword, bitShift));
            if (bytePos < endBytePos) {
                bitShift -= 8;
                bytePos++;
                dest[bytePos] = (jbyte)(carry = jvm::iushr(codeword, bitShift));
                if (endBytePos > bytePos) {
                    bitShift -= 8;
                    bytePos++;
                    dest[bytePos] = (jbyte)(carry = jvm::iushr(codeword, bitShift));
                    if (endBytePos > bytePos) {
                        bytePos++;
                        bitShift -= 8;
                        dest[bytePos] = (jbyte)(carry = jvm::ishl(codeword, -bitShift));
                    }
                }
            }
        }
        srcOff++;
    }
    return ((bitPos + 7) >> 3) - destOff;
}

// client!fi.a (II[BI[BI)I
jint HuffmanCodec::decode(jint destOff, jint count, jvm::JArray<jbyte> dest, jvm::JArray<jbyte> src, jint srcOff) {
    if (count == 0) {
        return 0;
    }
    jint node = 0;
    jint destEnd = count;
    jint srcPos = srcOff;
    while (true) {
        jbyte bits = src[srcPos];
        if (bits < 0) {
            node = this->symbolTree[node];
        } else {
            node++;
        }
        jint sym0 = 0;
        if ((sym0 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym0);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x40) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym1 = 0;
        if ((sym1 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym1);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x20) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym2 = 0;
        if ((sym2 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym2);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x10) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym3 = 0;
        if ((sym3 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym3);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x8) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym4 = 0;
        if ((sym4 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym4);
            if (destEnd <= destOff) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x4) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym5 = 0;
        if ((sym5 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym5);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x2) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym6 = 0;
        if ((sym6 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym6);
            if (destOff >= destEnd) {
                break;
            }
            node = 0;
        }
        if ((bits & 0x1) == 0) {
            node++;
        } else {
            node = this->symbolTree[node];
        }
        jint sym7 = 0;
        if ((sym7 = this->symbolTree[node]) < 0) {
            dest[destOff++] = (jbyte)(~sym7);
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
