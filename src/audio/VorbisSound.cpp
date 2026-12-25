#include "audio/VorbisSound.h"

#include <cmath>

#include "audio/PcmSound.h"
#include "audio/VorbisCodebook.h"
#include "audio/VorbisFloor.h"
#include "audio/VorbisMapping.h"
#include "audio/VorbisResidue.h"
#include "cache/Js5.h"
#include "core/Buffer.h"
#include "core/IntUtils.h"
#include "core/Node.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Array<float> VorbisSound::trigB1;
Array<float> VorbisSound::trigC1;
Array<int> VorbisSound::bitReverse0;
Array<Ref<VorbisResidue>> VorbisSound::residues;
Array<bool> VorbisSound::modeBlockFlags;
int VorbisSound::blockSize1;
Array<Ref<VorbisMapping>> VorbisSound::mappings;
Array<float> VorbisSound::trigA1;
Array<float> VorbisSound::trigA0;
int VorbisSound::blockSize0;
Array<float> VorbisSound::vector;
Array<Ref<VorbisCodebook>> VorbisSound::codebooks;
Array<Ref<VorbisFloor>> VorbisSound::floors;
Array<int> VorbisSound::bitReverse1;
Array<float> VorbisSound::trigB0;
Array<float> VorbisSound::trigC0;
Array<int> VorbisSound::modeMappings;
int VorbisSound::position;
int VorbisSound::bitPosition;
Array<int8_t> VorbisSound::bytes;
bool VorbisSound::codebooksLoaded = false;

VorbisSound::VorbisSound(Array<int8_t> bytes) {
    decode(bytes);
}

float VorbisSound::float32Unpack(int x) {
    int mantissa = x & 0x1FFFFF;
    int sign = x & INT32_MIN;
    int exponent = (x >> 21) & 0x3FF;
    if (sign != 0) {
        mantissa = -mantissa;
    }
    return (float)((double)mantissa * std::pow(2.0, (double)(exponent - 788)));
}

bool VorbisSound::ensureCodebooksLoaded(Ref<Js5> js5) {
    if (!codebooksLoaded) {
        Array<int8_t> data = js5->fetchFile(0, 0);
        if (data == nullptr) {
            return false;
        }
        decodeCodebooks(data);
        codebooksLoaded = true;
    }
    return true;
}

Ref<VorbisSound> VorbisSound::create(Ref<Js5> js5, int archive, int file) {
    if (ensureCodebooksLoaded(js5)) {
        Array<int8_t> data = js5->fetchFile(archive, file);
        return data == nullptr ? Ref<VorbisSound>() : makeRef<VorbisSound>(data);
    } else {
        js5->isFileReady(file, archive);
        return nullptr;
    }
}

int VorbisSound::readBit() {
    int bit = shr(bytes[position], bitPosition) & 0x1;
    bitPosition++;
    position += bitPosition >> 3;
    bitPosition &= 0x7;
    return bit;
}

void VorbisSound::setBytes(Array<int8_t> data) {
    bytes = data;
    position = 0;
    bitPosition = 0;
}

void VorbisSound::decodeCodebooks(Array<int8_t> data) {
    setBytes(data);
    blockSize0 = shl(0x1, readBits(4));
    blockSize1 = shl(0x1, readBits(4));
    vector = Array<float>(blockSize1);
    int count = 0;
    int blockSize = 0;
    int halfBlock = 0;
    int quarterBlock = 0;
    int eighthBlock = 0;
    for (count = 0; count < 2; count++) {
        blockSize = count == 0 ? blockSize0 : blockSize1;
        halfBlock = blockSize >> 1;
        quarterBlock = blockSize >> 2;
        eighthBlock = blockSize >> 3;
        Array<float> trigA = Array<float>(halfBlock);
        for (int i = 0; i < quarterBlock; i++) {
            trigA[i * 2] = (float)std::cos((double)(i * 4) * 3.141592653589793 / (double)blockSize);
            trigA[i * 2 + 1] = -((float)std::sin((double)(i * 4) * 3.141592653589793 / (double)blockSize));
        }
        Array<float> trigB = Array<float>(halfBlock);
        for (int i = 0; i < quarterBlock; i++) {
            trigB[i * 2] = (float)std::cos((double)(i * 2 + 1) * 3.141592653589793 / (double)(blockSize * 2));
            trigB[i * 2 + 1] = (float)std::sin((double)(i * 2 + 1) * 3.141592653589793 / (double)(blockSize * 2));
        }
        Array<float> trigC = Array<float>(quarterBlock);
        for (int i = 0; i < eighthBlock; i++) {
            trigC[i * 2] = (float)std::cos((double)(i * 4 + 2) * 3.141592653589793 / (double)blockSize);
            trigC[i * 2 + 1] = -((float)std::sin((double)(i * 4 + 2) * 3.141592653589793 / (double)blockSize));
        }
        Array<int> bitRev = Array<int>(eighthBlock);
        int logN = IntUtils::bitCount(eighthBlock - 1);
        for (int i = 0; i < eighthBlock; i++) {
            bitRev[i] = IntUtils::bitReverse(logN, i);
        }
        if (count == 0) {
            trigA0 = trigA;
            trigB0 = trigB;
            trigC0 = trigC;
            bitReverse0 = bitRev;
        } else {
            trigA1 = trigA;
            trigB1 = trigB;
            trigC1 = trigC;
            bitReverse1 = bitRev;
        }
    }
    count = readBits(8) + 1;
    codebooks = Array<Ref<VorbisCodebook>>(count);
    for (blockSize = 0; blockSize < count; blockSize++) {
        codebooks[blockSize] = makeRef<VorbisCodebook>();
    }
    blockSize = readBits(6) + 1;
    for (halfBlock = 0; halfBlock < blockSize; halfBlock++) {
        readBits(16);
    }
    blockSize = readBits(6) + 1;
    floors = Array<Ref<VorbisFloor>>(blockSize);
    for (halfBlock = 0; halfBlock < blockSize; halfBlock++) {
        floors[halfBlock] = makeRef<VorbisFloor>();
    }
    halfBlock = readBits(6) + 1;
    residues = Array<Ref<VorbisResidue>>(halfBlock);
    for (quarterBlock = 0; quarterBlock < halfBlock; quarterBlock++) {
        residues[quarterBlock] = makeRef<VorbisResidue>();
    }
    quarterBlock = readBits(6) + 1;
    mappings = Array<Ref<VorbisMapping>>(quarterBlock);
    for (eighthBlock = 0; eighthBlock < quarterBlock; eighthBlock++) {
        mappings[eighthBlock] = makeRef<VorbisMapping>();
    }
    eighthBlock = readBits(6) + 1;
    modeBlockFlags = Array<bool>(eighthBlock);
    modeMappings = Array<int>(eighthBlock);
    for (int i = 0; i < eighthBlock; i++) {
        modeBlockFlags[i] = readBit() != 0;
        readBits(16);
        readBits(16);
        modeMappings[i] = readBits(8);
    }
}

int VorbisSound::readBits(int len) {
    int result = 0;
    int shift = 0;
    int bitsAvail = 0;
    while (len >= 8 - bitPosition) {
        bitsAvail = 8 - bitPosition;
        int mask = shl(0x1, bitsAvail) - 1;
        result += shl(shr(bytes[position], bitPosition) & mask, shift);
        bitPosition = 0;
        position++;
        shift += bitsAvail;
        len -= bitsAvail;
    }
    if (len > 0) {
        bitsAvail = shl(0x1, len) - 1;
        result += shl(shr(bytes[position], bitPosition) & bitsAvail, shift);
        bitPosition += len;
    }
    return result;
}

Ref<PcmSound> VorbisSound::toPcmSound(Array<int> budget) {
    if (budget != nullptr && budget[0] <= 0) {
        return nullptr;
    }
    if (samples == nullptr) {
        prevN = 0;
        prevVector = Array<float>(blockSize1);
        samples = Array<int8_t>(samplesLen);
        sampleIndex = 0;
        packetIndex = 0;
    }
    while (packetIndex < packets.length()) {
        if (budget != nullptr && budget[0] <= 0) {
            return nullptr;
        }
        Array<float> decoded = decodePacket(packetIndex);
        if (decoded != nullptr) {
            int writePos = sampleIndex;
            int sampleCount = decoded.length();
            if (sampleCount > samplesLen - writePos) {
                sampleCount = samplesLen - writePos;
            }
            for (int i = 0; i < sampleCount; i++) {
                int sample = truncToInt(decoded[i] * 128.0f + 128.0f);
                if ((sample & -256) != 0) {
                    sample = ~sample >> 31;
                }
                samples[writePos++] = (int8_t)(sample - 128);
            }
            if (budget != nullptr) {
                budget[0] -= writePos - sampleIndex;
            }
            sampleIndex = writePos;
        }
        packetIndex++;
    }
    prevVector = nullptr;
    Array<int8_t> finalSamples = samples;
    samples = nullptr;
    return makeRef<PcmSound>(rate, finalSamples, start, end, pingPongLoop);
}

void VorbisSound::decode(Array<int8_t> data) {
    Ref<Buffer> buffer = makeRef<Buffer>(data);
    rate = buffer->g4();
    samplesLen = buffer->g4();
    start = buffer->g4();
    end = buffer->g4();
    if (end < 0) {
        end = ~end;
        pingPongLoop = true;
    }
    int packetsLen = buffer->g4();
    packets = Array<Array<int8_t>>(packetsLen);
    for (int i = 0; i < packetsLen; i++) {
        int len = 0;
        int n = 0;
        do {
            n = buffer->g1();
            len += n;
        } while (n >= 255);
        Array<int8_t> packet = Array<int8_t>(len);
        buffer->gdata(len, packet);
        packets[i] = packet;
    }
}

Array<float> VorbisSound::decodePacket(int index) {
    setBytes(packets[index]);
    readBit();
    int modeNumber = readBits(IntUtils::bitCount(modeMappings.length() - 1));
    bool modeBlockFlag = modeBlockFlags[modeNumber];
    int n = modeBlockFlag ? blockSize1 : blockSize0;
    bool previousWindowFlag = false;
    bool nextWindowFlag = false;
    if (modeBlockFlag) {
        previousWindowFlag = readBit() != 0;
        nextWindowFlag = readBit() != 0;
    }
    int windowCenter = n >> 1;
    int leftWindowStart = 0;
    int leftWindowEnd = 0;
    int leftN = 0;
    if (modeBlockFlag && !previousWindowFlag) {
        leftWindowStart = (n >> 2) - (blockSize0 >> 2);
        leftWindowEnd = (n >> 2) + (blockSize0 >> 2);
        leftN = blockSize0 >> 1;
    } else {
        leftWindowStart = 0;
        leftWindowEnd = windowCenter;
        leftN = n >> 1;
    }
    int rightWindowStart = 0;
    int rightWindowEnd = 0;
    int rightN = 0;
    if (modeBlockFlag && !nextWindowFlag) {
        rightWindowStart = n - (n >> 2) - (blockSize0 >> 2);
        rightWindowEnd = n + (blockSize0 >> 2) - (n >> 2);
        rightN = blockSize0 >> 1;
    } else {
        rightWindowStart = windowCenter;
        rightWindowEnd = n;
        rightN = n >> 1;
    }
    Ref<VorbisMapping> mapping = mappings[modeMappings[modeNumber]];
    int submapNumber = mapping->mux;
    int floorNumber = mapping->submapFloor[submapNumber];
    bool noResidue = !floors[floorNumber]->decodePacket();
    for (int i = 0; i < mapping->submaps; i++) {
        Ref<VorbisResidue> residue = residues[mapping->submapResidue[i]];
        Array<float> vec = vector;
        residue->synthesize(vec, n >> 1, noResidue);
    }
    int floorIdx = 0;
    if (!noResidue) {
        floorNumber = mapping->mux;
        floorIdx = mapping->submapFloor[floorNumber];
        floors[floorIdx]->synthesize(vector, n >> 1);
    }
    int i = 0;
    if (noResidue) {
        for (floorNumber = n >> 1; floorNumber < n; floorNumber++) {
            vector[floorNumber] = 0.0f;
        }
    } else {
        int n2 = n >> 1;
        int n4 = n >> 2;
        int n8 = n >> 3;
        Array<float> vec = vector;
        for (int k = 0; k < n2; k++) {
            vec[k] *= 0.5f;
        }
        for (int k = n2; k < n; k++) {
            vec[k] = -vec[n - k - 1];
        }
        Array<float> trigA = modeBlockFlag ? trigA1 : trigA0;
        Array<float> trigB = modeBlockFlag ? trigB1 : trigB0;
        Array<float> trigC = modeBlockFlag ? trigC1 : trigC0;
        Array<int> bitRev = modeBlockFlag ? bitReverse1 : bitReverse0;
        int k = 0;
        float a = 0;
        float b = 0;
        float c = 0;
        float d = 0;
        for (k = 0; k < n4; k++) {
            a = vec[k * 4] - vec[n - k * 4 - 1];
            b = vec[k * 4 + 2] - vec[n - k * 4 - 3];
            c = trigA[k * 2];
            d = trigA[k * 2 + 1];
            vec[n - k * 4 - 1] = a * c - b * d;
            vec[n - k * 4 - 3] = a * d + b * c;
        }
        float e = 0;
        float f = 0;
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
        int logN = IntUtils::bitCount(n - 1);
        int stage = 0;
        int stride = 0;
        int halfStride = 0;
        int block = 0;
        for (stage = 0; stage < logN - 3; stage++) {
            stride = shr(n, stage + 2);
            halfStride = shl(0x8, stage);
            for (block = 0; block < shl(0x2, stage); block++) {
                int off1 = n - stride * 2 * block;
                int off2 = n - stride * (block * 2 + 1);
                for (int j = 0; j < shr(n, stage + 4); j++) {
                    int idx = j * 4;
                    float p = vec[off1 - idx - 1];
                    float q = vec[off1 - idx - 3];
                    float r = vec[off2 - idx - 1];
                    float t = vec[off2 - idx - 3];
                    vec[off1 - idx - 1] = p + r;
                    vec[off1 - idx - 3] = q + t;
                    float tw1 = trigA[j * halfStride];
                    float tw2 = trigA[j * halfStride + 1];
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
            float g = vec[n - stage * 2 - 1];
            float cross1 = c * (d - f) + b * (e + g);
            vec[n2 + stage * 2] = (d + f + cross1) * 0.5f;
            vec[n - stage * 2 - 2] = (d + f - cross1) * 0.5f;
            float cross2 = c * (e + g) - b * (d - f);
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
            b = (float)std::sin(((double)(stage - leftWindowStart) + 0.5) / (double)leftN * 0.5 * 3.141592653589793);
            vector[stage] *= (float)std::sin((double)b * 1.5707963267948966 * (double)b);
        }
        for (stage = rightWindowStart; stage < rightWindowEnd; stage++) {
            b = (float)std::sin(((double)(stage - rightWindowStart) + 0.5) / (double)rightN * 0.5 * 3.141592653589793 + 1.5707963267948966);
            vector[stage] *= (float)std::sin((double)b * 1.5707963267948966 * (double)b);
        }
    }
    Array<float> output = nullptr;
    if (prevN > 0) {
        floorIdx = (prevN + n) >> 2;
        output = Array<float>(floorIdx);
        int j = 0;
        if (!prevNoResidue) {
            for (i = 0; i < prevQuarter; i++) {
                j = (prevN >> 1) + i;
                output[i] += prevVector[j];
            }
        }
        if (!noResidue) {
            for (i = leftWindowStart; i < n >> 1; i++) {
                j = output.length() + i - (n >> 1);
                output[j] += vector[i];
            }
        }
    }
    Array<float> temp = prevVector;
    prevVector = vector;
    vector = temp;
    prevN = n;
    prevQuarter = rightWindowEnd - (n >> 1);
    prevNoResidue = noResidue;
    return output;
}

} // namespace rt4
