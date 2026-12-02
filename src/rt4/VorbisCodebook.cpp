// rt4/VorbisCodebook.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VorbisCodebook.h"

#include <cmath>

#include "rt4/IntUtils.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VorbisCodebook --------------------------------------------------------

// client!ji.<init> ()V
VorbisCodebook::VorbisCodebook() {
    VorbisSound::readBits(24);
    this->dimensions = VorbisSound::readBits(16);
    this->entries = VorbisSound::readBits(24);
    this->lengths = jvm::JArray<jint>(this->entries);
    jboolean ordered = VorbisSound::readBit() != 0;
    jint currentEntry = 0;
    jint currentLength = 0;
    jint j = 0;
    if (ordered) {
        currentEntry = 0;
        currentLength = VorbisSound::readBits(5) + 1;
        while (currentEntry < this->entries) {
            jint count = VorbisSound::readBits(IntUtils::bitCount(this->entries - currentEntry));
            for (j = 0; j < count; j++) {
                this->lengths[currentEntry++] = currentLength;
            }
            currentLength++;
        }
    } else {
        jboolean sparse = VorbisSound::readBit() != 0;
        for (currentLength = 0; currentLength < this->entries; currentLength++) {
            if (sparse && VorbisSound::readBit() == 0) {
                this->lengths[currentLength] = 0;
            } else {
                this->lengths[currentLength] = VorbisSound::readBits(5) + 1;
            }
        }
    }
    this->createEntryTree();
    currentEntry = VorbisSound::readBits(4);
    if (currentEntry > 0) {
        jfloat minimumValue = VorbisSound::float32Unpack(VorbisSound::readBits(32));
        jfloat deltaValue = VorbisSound::float32Unpack(VorbisSound::readBits(32));
        j = VorbisSound::readBits(4) + 1;
        jboolean sequenceP = VorbisSound::readBit() != 0;
        jint lookupValues = 0;
        if (currentEntry == 1) {
            lookupValues = VorbisCodebook::lookup1Values(this->entries, this->dimensions);
        } else {
            lookupValues = this->entries * this->dimensions;
        }
        this->multiplicands = jvm::JArray<jint>(lookupValues);
        jint i = 0;
        for (i = 0; i < lookupValues; i++) {
            this->multiplicands[i] = VorbisSound::readBits(j);
        }
        this->valueVector = jvm::newArray2D<jfloat>(this->entries, this->dimensions);
        jfloat last = 0;
        jint indexDivisor = 0;
        jint dim = 0;
        if (currentEntry == 1) {
            for (i = 0; i < this->entries; i++) {
                last = 0.0f;
                indexDivisor = 1;
                for (dim = 0; dim < this->dimensions; dim++) {
                    jint lookupOffset = jvm::irem(jvm::idiv(i, indexDivisor), lookupValues);
                    jfloat value = (jfloat)this->multiplicands[lookupOffset] * deltaValue + minimumValue + last;
                    this->valueVector[i][dim] = value;
                    if (sequenceP) {
                        last = value;
                    }
                    indexDivisor *= lookupValues;
                }
            }
        } else {
            for (i = 0; i < this->entries; i++) {
                last = 0.0f;
                indexDivisor = i * this->dimensions;
                for (dim = 0; dim < this->dimensions; dim++) {
                    jfloat value = (jfloat)this->multiplicands[indexDivisor] * deltaValue + minimumValue + last;
                    this->valueVector[i][dim] = value;
                    if (sequenceP) {
                        last = value;
                    }
                    indexDivisor++;
                }
            }
        }
    }
}

VorbisCodebook::~VorbisCodebook() {
}

// client!ji.a (II)I
jint VorbisCodebook::lookup1Values(jint entries, jint dimensions) {
    jint returnValue = 0;
    for (returnValue = jvm::d2i(std::pow((jdouble)entries, 1.0 / (jdouble)dimensions)) + 1; IntUtils::pow(dimensions, returnValue) > entries; returnValue--) {
    }
    return returnValue;
}

// client!ji.a ()[F
jvm::JArray<jfloat> VorbisCodebook::decodeVq() {
    return this->valueVector[this->decodeScalar()];
}

// client!ji.b ()V
void VorbisCodebook::createEntryTree() {
    jvm::JArray<jint> codewords = jvm::JArray<jint>(this->entries);
    jvm::JArray<jint> currentCodes = jvm::JArray<jint>(33);
    jint i = 0;
    jint length = 0;
    jint highBit = 0;
    jint code = 0;
    jint nextCode = 0;
    jint depth = 0;
    jint bit = 0;
    for (i = 0; i < this->entries; i++) {
        length = this->lengths[i];
        if (length != 0) {
            highBit = jvm::ishl(0x1, (32 - length));
            code = currentCodes[length];
            codewords[i] = code;
            jint prevCode = 0;
            if ((code & highBit) == 0) {
                nextCode = code | highBit;
                for (depth = length - 1; depth >= 1; depth--) {
                    prevCode = currentCodes[depth];
                    if (prevCode != code) {
                        break;
                    }
                    bit = jvm::ishl(0x1, (32 - depth));
                    if ((prevCode & bit) != 0) {
                        currentCodes[depth] = currentCodes[depth - 1];
                        break;
                    }
                    currentCodes[depth] = prevCode | bit;
                }
            } else {
                nextCode = currentCodes[length - 1];
            }
            currentCodes[length] = nextCode;
            for (depth = length + 1; depth <= 32; depth++) {
                prevCode = currentCodes[depth];
                if (prevCode == code) {
                    currentCodes[depth] = nextCode;
                }
            }
        }
    }
    this->entryTree = jvm::JArray<jint>(8);
    jint treeSize = 0;
    for (i = 0; i < this->entries; i++) {
        length = this->lengths[i];
        if (length != 0) {
            highBit = codewords[i];
            code = 0;
            for (nextCode = 0; nextCode < length; nextCode++) {
                depth = jvm::iushr(JINT_MIN, nextCode);
                if ((highBit & depth) == 0) {
                    code++;
                } else {
                    if (this->entryTree[code] == 0) {
                        this->entryTree[code] = treeSize;
                    }
                    code = this->entryTree[code];
                }
                if (code >= this->entryTree.length()) {
                    jvm::JArray<jint> expanded = jvm::JArray<jint>(this->entryTree.length() * 2);
                    for (bit = 0; bit < this->entryTree.length(); bit++) {
                        expanded[bit] = this->entryTree[bit];
                    }
                    this->entryTree = expanded;
                }
            }
            this->entryTree[code] = ~i;
            if (code >= treeSize) {
                treeSize = code + 1;
            }
        }
    }
}

// client!ji.c ()I
jint VorbisCodebook::decodeScalar() {
    jint node = 0;
    for (node = 0; this->entryTree[node] >= 0; node = VorbisSound::readBit() == 0 ? node + 1 : this->entryTree[node]) {
    }
    return ~this->entryTree[node];
}


} // namespace rt4
