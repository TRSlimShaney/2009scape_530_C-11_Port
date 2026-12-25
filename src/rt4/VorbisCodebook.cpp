#include "rt4/VorbisCodebook.h"

#include <cmath>

#include "rt4/IntUtils.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

VorbisCodebook::VorbisCodebook() {
    VorbisSound::readBits(24);
    dimensions = VorbisSound::readBits(16);
    entries = VorbisSound::readBits(24);
    lengths = jvm::JArray<int>(entries);
    bool ordered = VorbisSound::readBit() != 0;
    int currentEntry = 0;
    int currentLength = 0;
    int j = 0;
    if (ordered) {
        currentEntry = 0;
        currentLength = VorbisSound::readBits(5) + 1;
        while (currentEntry < entries) {
            int count = VorbisSound::readBits(IntUtils::bitCount(entries - currentEntry));
            for (j = 0; j < count; j++) {
                lengths[currentEntry++] = currentLength;
            }
            currentLength++;
        }
    } else {
        bool sparse = VorbisSound::readBit() != 0;
        for (currentLength = 0; currentLength < entries; currentLength++) {
            if (sparse && VorbisSound::readBit() == 0) {
                lengths[currentLength] = 0;
            } else {
                lengths[currentLength] = VorbisSound::readBits(5) + 1;
            }
        }
    }
    createEntryTree();
    currentEntry = VorbisSound::readBits(4);
    if (currentEntry > 0) {
        float minimumValue = VorbisSound::float32Unpack(VorbisSound::readBits(32));
        float deltaValue = VorbisSound::float32Unpack(VorbisSound::readBits(32));
        j = VorbisSound::readBits(4) + 1;
        bool sequenceP = VorbisSound::readBit() != 0;
        int lookupValues = 0;
        if (currentEntry == 1) {
            lookupValues = lookup1Values(entries, dimensions);
        } else {
            lookupValues = entries * dimensions;
        }
        multiplicands = jvm::JArray<int>(lookupValues);
        int i = 0;
        for (i = 0; i < lookupValues; i++) {
            multiplicands[i] = VorbisSound::readBits(j);
        }
        valueVector = jvm::newArray2D<float>(entries, dimensions);
        float last = 0;
        int indexDivisor = 0;
        int dim = 0;
        if (currentEntry == 1) {
            for (i = 0; i < entries; i++) {
                last = 0.0f;
                indexDivisor = 1;
                for (dim = 0; dim < dimensions; dim++) {
                    int lookupOffset = jvm::irem(jvm::idiv(i, indexDivisor), lookupValues);
                    float value = (float)multiplicands[lookupOffset] * deltaValue + minimumValue + last;
                    valueVector[i][dim] = value;
                    if (sequenceP) {
                        last = value;
                    }
                    indexDivisor *= lookupValues;
                }
            }
        } else {
            for (i = 0; i < entries; i++) {
                last = 0.0f;
                indexDivisor = i * dimensions;
                for (dim = 0; dim < dimensions; dim++) {
                    float value = (float)multiplicands[indexDivisor] * deltaValue + minimumValue + last;
                    valueVector[i][dim] = value;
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

int VorbisCodebook::lookup1Values(int entries, int dimensions) {
    int returnValue = 0;
    for (returnValue = jvm::d2i(std::pow((double)entries, 1.0 / (double)dimensions)) + 1; IntUtils::pow(dimensions, returnValue) > entries; returnValue--) {
    }
    return returnValue;
}

jvm::JArray<float> VorbisCodebook::decodeVq() {
    return valueVector[decodeScalar()];
}

void VorbisCodebook::createEntryTree() {
    jvm::JArray<int> codewords = jvm::JArray<int>(entries);
    jvm::JArray<int> currentCodes = jvm::JArray<int>(33);
    int i = 0;
    int length = 0;
    int highBit = 0;
    int code = 0;
    int nextCode = 0;
    int depth = 0;
    int bit = 0;
    for (i = 0; i < entries; i++) {
        length = lengths[i];
        if (length != 0) {
            highBit = jvm::ishl(0x1, (32 - length));
            code = currentCodes[length];
            codewords[i] = code;
            int prevCode = 0;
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
    entryTree = jvm::JArray<int>(8);
    int treeSize = 0;
    for (i = 0; i < entries; i++) {
        length = lengths[i];
        if (length != 0) {
            highBit = codewords[i];
            code = 0;
            for (nextCode = 0; nextCode < length; nextCode++) {
                depth = jvm::iushr(INT32_MIN, nextCode);
                if ((highBit & depth) == 0) {
                    code++;
                } else {
                    if (entryTree[code] == 0) {
                        entryTree[code] = treeSize;
                    }
                    code = entryTree[code];
                }
                if (code >= entryTree.length()) {
                    jvm::JArray<int> expanded = jvm::JArray<int>(entryTree.length() * 2);
                    for (bit = 0; bit < entryTree.length(); bit++) {
                        expanded[bit] = entryTree[bit];
                    }
                    entryTree = expanded;
                }
            }
            entryTree[code] = ~i;
            if (code >= treeSize) {
                treeSize = code + 1;
            }
        }
    }
}

int VorbisCodebook::decodeScalar() {
    int node = 0;
    for (node = 0; entryTree[node] >= 0; node = VorbisSound::readBit() == 0 ? node + 1 : entryTree[node]) {
    }
    return ~entryTree[node];
}

} // namespace rt4
