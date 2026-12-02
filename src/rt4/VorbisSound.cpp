// rt4/VorbisSound.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VorbisSound.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/IntUtils.h"
#include "rt4/Js5.h"
#include "rt4/Node.h"
#include "rt4/PcmSound.h"
#include "rt4/VorbisCodebook.h"
#include "rt4/VorbisFloor.h"
#include "rt4/VorbisMapping.h"
#include "rt4/VorbisResidue.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VorbisSound -----------------------------------------------------------

jvm::JArray<jfloat> VorbisSound::trigB1;
jvm::JArray<jfloat> VorbisSound::trigC1;
jvm::JArray<jint> VorbisSound::bitReverse0;
jvm::JArray<jvm::Ref<VorbisResidue> > VorbisSound::residues;
jvm::JArray<jboolean> VorbisSound::modeBlockFlags;
jint VorbisSound::blockSize1;
jvm::JArray<jvm::Ref<VorbisMapping> > VorbisSound::mappings;
jvm::JArray<jfloat> VorbisSound::trigA1;
jvm::JArray<jfloat> VorbisSound::trigA0;
jint VorbisSound::blockSize0;
jvm::JArray<jfloat> VorbisSound::vector;
jvm::JArray<jvm::Ref<VorbisCodebook> > VorbisSound::codebooks;
jvm::JArray<jvm::Ref<VorbisFloor> > VorbisSound::floors;
jvm::JArray<jint> VorbisSound::bitReverse1;
jvm::JArray<jfloat> VorbisSound::trigB0;
jvm::JArray<jfloat> VorbisSound::trigC0;
jvm::JArray<jint> VorbisSound::modeMappings;
jint VorbisSound::position;
jint VorbisSound::bitPosition;
jvm::JArray<jbyte> VorbisSound::bytes;
jboolean VorbisSound::codebooksLoaded = false;

// client!jc.<init> ([B)V
VorbisSound::VorbisSound(jvm::JArray<jbyte> bytes) {
    this->decode(bytes);
}

VorbisSound::~VorbisSound() {
}

// client!jc.c (I)F
jfloat VorbisSound::float32Unpack(jint x) {
    jint mantissa = x & 0x1FFFFF;
    jint sign = x & JINT_MIN;
    jint exponent = (x >> 21) & 0x3FF;
    if (sign != 0) {
        mantissa = -mantissa;
    }
    return (jfloat)((jdouble)mantissa * std::pow(2.0, (jdouble)(exponent - 788)));
}

// client!jc.a (Lclient!ve;)Z
jboolean VorbisSound::ensureCodebooksLoaded(jvm::Ref<Js5> js5) {
    if (!VorbisSound::codebooksLoaded) {
        jvm::JArray<jbyte> data = js5->fetchFile(0, 0);
        if (data == nullptr) {
            return false;
        }
        VorbisSound::decodeCodebooks(data);
        VorbisSound::codebooksLoaded = true;
    }
    return true;
}

// client!jc.a (Lclient!ve;II)Lclient!jc;
jvm::Ref<VorbisSound> VorbisSound::create(jvm::Ref<Js5> js5, jint archive, jint file) {
    if (VorbisSound::ensureCodebooksLoaded(js5)) {
        jvm::JArray<jbyte> data = js5->fetchFile(archive, file);
        return data == nullptr ? jvm::Ref<VorbisSound>() : jvm::jnew<VorbisSound>(data);
    } else {
        js5->isFileReady(file, archive);
        return nullptr;
    }
}

// client!jc.b ()I
jint VorbisSound::readBit() {
    jint bit = (jvm::ishr(VorbisSound::bytes[VorbisSound::position], VorbisSound::bitPosition)) & 0x1;
    VorbisSound::bitPosition++;
    VorbisSound::position += VorbisSound::bitPosition >> 3;
    VorbisSound::bitPosition &= 0x7;
    return bit;
}

// client!jc.a ([BI)V
void VorbisSound::setBytes(jvm::JArray<jbyte> data) {
    VorbisSound::bytes = data;
    VorbisSound::position = 0;
    VorbisSound::bitPosition = 0;
}

// client!jc.b ([B)V
void VorbisSound::decodeCodebooks(jvm::JArray<jbyte> data) {
    VorbisSound::setBytes(data);
    VorbisSound::blockSize0 = jvm::ishl(0x1, VorbisSound::readBits(4));
    VorbisSound::blockSize1 = jvm::ishl(0x1, VorbisSound::readBits(4));
    VorbisSound::vector = jvm::JArray<jfloat>(VorbisSound::blockSize1);
    jint count = 0;
    jint blockSize = 0;
    jint halfBlock = 0;
    jint quarterBlock = 0;
    jint eighthBlock = 0;
    for (count = 0; count < 2; count++) {
        blockSize = count == 0 ? VorbisSound::blockSize0 : VorbisSound::blockSize1;
        halfBlock = blockSize >> 1;
        quarterBlock = blockSize >> 2;
        eighthBlock = blockSize >> 3;
        jvm::JArray<jfloat> trigA = jvm::JArray<jfloat>(halfBlock);
        for (jint i = 0; i < quarterBlock; i++) {
            trigA[i * 2] = (jfloat)std::cos((jdouble)(i * 4) * 3.141592653589793 / (jdouble)blockSize);
            trigA[i * 2 + 1] = -((jfloat)std::sin((jdouble)(i * 4) * 3.141592653589793 / (jdouble)blockSize));
        }
        jvm::JArray<jfloat> trigB = jvm::JArray<jfloat>(halfBlock);
        for (jint i = 0; i < quarterBlock; i++) {
            trigB[i * 2] = (jfloat)std::cos((jdouble)(i * 2 + 1) * 3.141592653589793 / (jdouble)(blockSize * 2));
            trigB[i * 2 + 1] = (jfloat)std::sin((jdouble)(i * 2 + 1) * 3.141592653589793 / (jdouble)(blockSize * 2));
        }
        jvm::JArray<jfloat> trigC = jvm::JArray<jfloat>(quarterBlock);
        for (jint i = 0; i < eighthBlock; i++) {
            trigC[i * 2] = (jfloat)std::cos((jdouble)(i * 4 + 2) * 3.141592653589793 / (jdouble)blockSize);
            trigC[i * 2 + 1] = -((jfloat)std::sin((jdouble)(i * 4 + 2) * 3.141592653589793 / (jdouble)blockSize));
        }
        jvm::JArray<jint> bitRev = jvm::JArray<jint>(eighthBlock);
        jint logN = IntUtils::bitCount(eighthBlock - 1);
        for (jint i = 0; i < eighthBlock; i++) {
            bitRev[i] = IntUtils::bitReverse(logN, i);
        }
        if (count == 0) {
            VorbisSound::trigA0 = trigA;
            VorbisSound::trigB0 = trigB;
            VorbisSound::trigC0 = trigC;
            VorbisSound::bitReverse0 = bitRev;
        } else {
            VorbisSound::trigA1 = trigA;
            VorbisSound::trigB1 = trigB;
            VorbisSound::trigC1 = trigC;
            VorbisSound::bitReverse1 = bitRev;
        }
    }
    count = VorbisSound::readBits(8) + 1;
    VorbisSound::codebooks = jvm::JArray<jvm::Ref<VorbisCodebook> >(count);
    for (blockSize = 0; blockSize < count; blockSize++) {
        VorbisSound::codebooks[blockSize] = jvm::jnew<VorbisCodebook>();
    }
    blockSize = VorbisSound::readBits(6) + 1;
    for (halfBlock = 0; halfBlock < blockSize; halfBlock++) {
        VorbisSound::readBits(16);
    }
    blockSize = VorbisSound::readBits(6) + 1;
    VorbisSound::floors = jvm::JArray<jvm::Ref<VorbisFloor> >(blockSize);
    for (halfBlock = 0; halfBlock < blockSize; halfBlock++) {
        VorbisSound::floors[halfBlock] = jvm::jnew<VorbisFloor>();
    }
    halfBlock = VorbisSound::readBits(6) + 1;
    VorbisSound::residues = jvm::JArray<jvm::Ref<VorbisResidue> >(halfBlock);
    for (quarterBlock = 0; quarterBlock < halfBlock; quarterBlock++) {
        VorbisSound::residues[quarterBlock] = jvm::jnew<VorbisResidue>();
    }
    quarterBlock = VorbisSound::readBits(6) + 1;
    VorbisSound::mappings = jvm::JArray<jvm::Ref<VorbisMapping> >(quarterBlock);
    for (eighthBlock = 0; eighthBlock < quarterBlock; eighthBlock++) {
        VorbisSound::mappings[eighthBlock] = jvm::jnew<VorbisMapping>();
    }
    eighthBlock = VorbisSound::readBits(6) + 1;
    VorbisSound::modeBlockFlags = jvm::JArray<jboolean>(eighthBlock);
    VorbisSound::modeMappings = jvm::JArray<jint>(eighthBlock);
    for (jint i = 0; i < eighthBlock; i++) {
        VorbisSound::modeBlockFlags[i] = VorbisSound::readBit() != 0;
        VorbisSound::readBits(16);
        VorbisSound::readBits(16);
        VorbisSound::modeMappings[i] = VorbisSound::readBits(8);
    }
}

// client!jc.e (I)I
jint VorbisSound::readBits(jint len) {
    jint result = 0;
    jint shift = 0;
    jint bitsAvail = 0;
    while (len >= 8 - VorbisSound::bitPosition) {
        bitsAvail = 8 - VorbisSound::bitPosition;
        jint mask = (jvm::ishl(0x1, bitsAvail)) - 1;
        result += jvm::ishl(((jvm::ishr(VorbisSound::bytes[VorbisSound::position], VorbisSound::bitPosition)) & mask), shift);
        VorbisSound::bitPosition = 0;
        VorbisSound::position++;
        shift += bitsAvail;
        len -= bitsAvail;
    }
    if (len > 0) {
        bitsAvail = (jvm::ishl(0x1, len)) - 1;
        result += jvm::ishl(((jvm::ishr(VorbisSound::bytes[VorbisSound::position], VorbisSound::bitPosition)) & bitsAvail), shift);
        VorbisSound::bitPosition += len;
    }
    return result;
}

// client!jc.a ([I)Lclient!kj;
jvm::Ref<PcmSound> VorbisSound::toPcmSound(jvm::JArray<jint> budget) {
    if (budget != nullptr && budget[0] <= 0) {
        return nullptr;
    }
    if (this->samples == nullptr) {
        this->prevN = 0;
        this->prevVector = jvm::JArray<jfloat>(VorbisSound::blockSize1);
        this->samples = jvm::JArray<jbyte>(this->samplesLen);
        this->sampleIndex = 0;
        this->packetIndex = 0;
    }
    while (this->packetIndex < this->packets.length()) {
        if (budget != nullptr && budget[0] <= 0) {
            return nullptr;
        }
        jvm::JArray<jfloat> decoded = this->decodePacket(this->packetIndex);
        if (decoded != nullptr) {
            jint writePos = this->sampleIndex;
            jint sampleCount = decoded.length();
            if (sampleCount > this->samplesLen - writePos) {
                sampleCount = this->samplesLen - writePos;
            }
            for (jint i = 0; i < sampleCount; i++) {
                jint sample = jvm::f2i((decoded[i] * 128.0f + 128.0f));
                if ((sample & -256) != 0) {
                    sample = ~sample >> 31;
                }
                this->samples[writePos++] = (jbyte)(sample - 128);
            }
            if (budget != nullptr) {
                budget[0] -= writePos - this->sampleIndex;
            }
            this->sampleIndex = writePos;
        }
        this->packetIndex++;
    }
    this->prevVector = nullptr;
    jvm::JArray<jbyte> finalSamples = this->samples;
    this->samples = nullptr;
    return jvm::jnew<PcmSound>(this->rate, finalSamples, this->start, this->end, this->pingPongLoop);
}

// client!jc.a ([B)V
void VorbisSound::decode(jvm::JArray<jbyte> data) {
    jvm::Ref<Buffer> buffer = jvm::jnew<Buffer>(data);
    this->rate = buffer->g4();
    this->samplesLen = buffer->g4();
    this->start = buffer->g4();
    this->end = buffer->g4();
    if (this->end < 0) {
        this->end = ~this->end;
        this->pingPongLoop = true;
    }
    jint packetsLen = buffer->g4();
    this->packets = jvm::JArray<jvm::JArray<jbyte> >(packetsLen);
    for (jint i = 0; i < packetsLen; i++) {
        jint len = 0;
        jint n = 0;
        do {
            n = buffer->g1();
            len += n;
        } while (n >= 255);
        jvm::JArray<jbyte> packet = jvm::JArray<jbyte>(len);
        buffer->gdata(len, packet);
        this->packets[i] = packet;
    }
}

// client!jc.d (I)[F
jvm::JArray<jfloat> VorbisSound::decodePacket(jint index) {
    VorbisSound::setBytes(this->packets[index]);
    VorbisSound::readBit();
    jint modeNumber = VorbisSound::readBits(IntUtils::bitCount(VorbisSound::modeMappings.length() - 1));
    jboolean modeBlockFlag = VorbisSound::modeBlockFlags[modeNumber];
    jint n = modeBlockFlag ? VorbisSound::blockSize1 : VorbisSound::blockSize0;
    jboolean previousWindowFlag = false;
    jboolean nextWindowFlag = false;
    if (modeBlockFlag) {
        previousWindowFlag = VorbisSound::readBit() != 0;
        nextWindowFlag = VorbisSound::readBit() != 0;
    }
    jint windowCenter = n >> 1;
    jint leftWindowStart = 0;
    jint leftWindowEnd = 0;
    jint leftN = 0;
    if (modeBlockFlag && !previousWindowFlag) {
        leftWindowStart = (n >> 2) - (VorbisSound::blockSize0 >> 2);
        leftWindowEnd = (n >> 2) + (VorbisSound::blockSize0 >> 2);
        leftN = VorbisSound::blockSize0 >> 1;
    } else {
        leftWindowStart = 0;
        leftWindowEnd = windowCenter;
        leftN = n >> 1;
    }
    jint rightWindowStart = 0;
    jint rightWindowEnd = 0;
    jint rightN = 0;
    if (modeBlockFlag && !nextWindowFlag) {
        rightWindowStart = n - (n >> 2) - (VorbisSound::blockSize0 >> 2);
        rightWindowEnd = n + (VorbisSound::blockSize0 >> 2) - (n >> 2);
        rightN = VorbisSound::blockSize0 >> 1;
    } else {
        rightWindowStart = windowCenter;
        rightWindowEnd = n;
        rightN = n >> 1;
    }
    jvm::Ref<VorbisMapping> mapping = VorbisSound::mappings[VorbisSound::modeMappings[modeNumber]];
    jint submapNumber = mapping->mux;
    jint floorNumber = mapping->submapFloor[submapNumber];
    jboolean noResidue = !VorbisSound::floors[floorNumber]->decodePacket();
    for (jint i = 0; i < mapping->submaps; i++) {
        jvm::Ref<VorbisResidue> residue = VorbisSound::residues[mapping->submapResidue[i]];
        jvm::JArray<jfloat> vec = VorbisSound::vector;
        residue->synthesize(vec, n >> 1, noResidue);
    }
    jint floorIdx = 0;
    if (!noResidue) {
        floorNumber = mapping->mux;
        floorIdx = mapping->submapFloor[floorNumber];
        VorbisSound::floors[floorIdx]->synthesize(VorbisSound::vector, n >> 1);
    }
    jint i = 0;
    if (noResidue) {
        for (floorNumber = n >> 1; floorNumber < n; floorNumber++) {
            VorbisSound::vector[floorNumber] = 0.0f;
        }
    } else {
        jint n2 = n >> 1;
        jint n4 = n >> 2;
        jint n8 = n >> 3;
        jvm::JArray<jfloat> vec = VorbisSound::vector;
        for (jint k = 0; k < n2; k++) {
            vec[k] *= 0.5f;
        }
        for (jint k = n2; k < n; k++) {
            vec[k] = -vec[n - k - 1];
        }
        jvm::JArray<jfloat> trigA = modeBlockFlag ? VorbisSound::trigA1 : VorbisSound::trigA0;
        jvm::JArray<jfloat> trigB = modeBlockFlag ? VorbisSound::trigB1 : VorbisSound::trigB0;
        jvm::JArray<jfloat> trigC = modeBlockFlag ? VorbisSound::trigC1 : VorbisSound::trigC0;
        jvm::JArray<jint> bitRev = modeBlockFlag ? VorbisSound::bitReverse1 : VorbisSound::bitReverse0;
        jint k = 0;
        jfloat a = 0;
        jfloat b = 0;
        jfloat c = 0;
        jfloat d = 0;
        for (k = 0; k < n4; k++) {
            a = vec[k * 4] - vec[n - k * 4 - 1];
            b = vec[k * 4 + 2] - vec[n - k * 4 - 3];
            c = trigA[k * 2];
            d = trigA[k * 2 + 1];
            vec[n - k * 4 - 1] = a * c - b * d;
            vec[n - k * 4 - 3] = a * d + b * c;
        }
        jfloat e = 0;
        jfloat f = 0;
        for (k = 0; k < n8; k++) {
            a = vec[n2 + k * 4 + 3];
            b = vec[n2 + k * 4 + 1];
            c = vec[k * 4 + 3];
            d = vec[k * 4 + 1];
            vec[n2 + k * 4 + 3] = a + c;
            vec[n2 + k * 4 + 1] = b + d;
            e = trigA[n2 - k * 4 - 4];
            f = trigA[n2 - k * 4 - 3];
            vec[k * 4 + 3] = (a - c) * e - (b - d) * f;
            vec[k * 4 + 1] = (b - d) * e + (a - c) * f;
        }
        jint logN = IntUtils::bitCount(n - 1);
        jint stage = 0;
        jint stride = 0;
        jint halfStride = 0;
        jint block = 0;
        for (stage = 0; stage < logN - 3; stage++) {
            stride = jvm::ishr(n, (stage + 2));
            halfStride = jvm::ishl(0x8, stage);
            for (block = 0; block < jvm::ishl(0x2, stage); block++) {
                jint off1 = n - stride * 2 * block;
                jint off2 = n - stride * (block * 2 + 1);
                for (jint j = 0; j < jvm::ishr(n, (stage + 4)); j++) {
                    jint idx = j * 4;
                    jfloat p = vec[off1 - idx - 1];
                    jfloat q = vec[off1 - idx - 3];
                    jfloat r = vec[off2 - idx - 1];
                    jfloat t = vec[off2 - idx - 3];
                    vec[off1 - idx - 1] = p + r;
                    vec[off1 - idx - 3] = q + t;
                    jfloat tw1 = trigA[j * halfStride];
                    jfloat tw2 = trigA[j * halfStride + 1];
                    vec[off2 - idx - 1] = (p - r) * tw1 - (q - t) * tw2;
                    vec[off2 - idx - 3] = (q - t) * tw1 + (p - r) * tw2;
                }
            }
        }
        for (stage = 1; stage < n8 - 1; stage++) {
            stride = bitRev[stage];
            if (stage < stride) {
                halfStride = stage * 8;
                block = stride * 8;
                e = vec[halfStride + 1];
                vec[halfStride + 1] = vec[block + 1];
                vec[block + 1] = e;
                e = vec[halfStride + 3];
                vec[halfStride + 3] = vec[block + 3];
                vec[block + 3] = e;
                e = vec[halfStride + 5];
                vec[halfStride + 5] = vec[block + 5];
                vec[block + 5] = e;
                e = vec[halfStride + 7];
                vec[halfStride + 7] = vec[block + 7];
                vec[block + 7] = e;
            }
        }
        for (stage = 0; stage < n2; stage++) {
            vec[stage] = vec[stage * 2 + 1];
        }
        for (stage = 0; stage < n8; stage++) {
            vec[n - stage * 2 - 1] = vec[stage * 4];
            vec[n - stage * 2 - 2] = vec[stage * 4 + 1];
            vec[n - n4 - stage * 2 - 1] = vec[stage * 4 + 2];
            vec[n - n4 - stage * 2 - 2] = vec[stage * 4 + 3];
        }
        for (stage = 0; stage < n8; stage++) {
            b = trigC[stage * 2];
            c = trigC[stage * 2 + 1];
            d = vec[n2 + stage * 2];
            e = vec[n2 + stage * 2 + 1];
            f = vec[n - stage * 2 - 2];
            jfloat g = vec[n - stage * 2 - 1];
            jfloat cross1 = c * (d - f) + b * (e + g);
            vec[n2 + stage * 2] = (d + f + cross1) * 0.5f;
            vec[n - stage * 2 - 2] = (d + f - cross1) * 0.5f;
            jfloat cross2 = c * (e + g) - b * (d - f);
            vec[n2 + stage * 2 + 1] = (e + cross2 - g) * 0.5f;
            vec[n - stage * 2 - 1] = (g + cross2 - e) * 0.5f;
        }
        for (stage = 0; stage < n4; stage++) {
            vec[stage] = vec[stage * 2 + n2] * trigB[stage * 2] + vec[stage * 2 + n2 + 1] * trigB[stage * 2 + 1];
            vec[n2 - stage - 1] = vec[stage * 2 + n2] * trigB[stage * 2 + 1] - vec[stage * 2 + n2 + 1] * trigB[stage * 2];
        }
        for (stage = 0; stage < n4; stage++) {
            vec[n + stage - n4] = -vec[stage];
        }
        for (stage = 0; stage < n4; stage++) {
            vec[stage] = vec[n4 + stage];
        }
        for (stage = 0; stage < n4; stage++) {
            vec[n4 + stage] = -vec[n4 - stage - 1];
        }
        for (stage = 0; stage < n4; stage++) {
            vec[n2 + stage] = vec[n - stage - 1];
        }
        for (stage = leftWindowStart; stage < leftWindowEnd; stage++) {
            b = (jfloat)std::sin(((jdouble)(stage - leftWindowStart) + 0.5) / (jdouble)leftN * 0.5 * 3.141592653589793);
            VorbisSound::vector[stage] *= (jfloat)std::sin((jdouble)b * 1.5707963267948966 * (jdouble)b);
        }
        for (stage = rightWindowStart; stage < rightWindowEnd; stage++) {
            b = (jfloat)std::sin(((jdouble)(stage - rightWindowStart) + 0.5) / (jdouble)rightN * 0.5 * 3.141592653589793 + 1.5707963267948966);
            VorbisSound::vector[stage] *= (jfloat)std::sin((jdouble)b * 1.5707963267948966 * (jdouble)b);
        }
    }
    jvm::JArray<jfloat> output = nullptr;
    if (this->prevN > 0) {
        floorIdx = (this->prevN + n) >> 2;
        output = jvm::JArray<jfloat>(floorIdx);
        jint j = 0;
        if (!this->prevNoResidue) {
            for (i = 0; i < this->prevQuarter; i++) {
                j = (this->prevN >> 1) + i;
                output[i] += this->prevVector[j];
            }
        }
        if (!noResidue) {
            for (i = leftWindowStart; i < n >> 1; i++) {
                j = output.length() + i - (n >> 1);
                output[j] += VorbisSound::vector[i];
            }
        }
    }
    jvm::JArray<jfloat> temp = this->prevVector;
    this->prevVector = VorbisSound::vector;
    VorbisSound::vector = temp;
    this->prevN = n;
    this->prevQuarter = rightWindowEnd - (n >> 1);
    this->prevNoResidue = noResidue;
    return output;
}


} // namespace rt4
