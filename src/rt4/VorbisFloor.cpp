// rt4/VorbisFloor.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/VorbisFloor.h"

#include "rt4/IntUtils.h"
#include "rt4/VorbisCodebook.h"
#include "rt4/VorbisSound.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- VorbisFloor -----------------------------------------------------------

jvm::JArray<jint> VorbisFloor::RANGES;
jvm::JArray<jfloat> VorbisFloor::INVERSE_DB_TABLE;
jvm::JArray<jboolean> VorbisFloor::step2Flag;
jvm::JArray<jint> VorbisFloor::currentXList;
jvm::JArray<jint> VorbisFloor::y;

// client!ie.<init> ()V
VorbisFloor::VorbisFloor() {
    jint type = VorbisSound::readBits(16);
    if (type != 1) {
        throw jvm::RuntimeException();
    }
    jint partitionCount = VorbisSound::readBits(5);
    jint maxClass = 0;
    this->classList = jvm::JArray<jint>(partitionCount);
    jint i = 0;
    jint classNum = 0;
    for (i = 0; i < partitionCount; i++) {
        classNum = VorbisSound::readBits(4);
        this->classList[i] = classNum;
        if (classNum >= maxClass) {
            maxClass = classNum + 1;
        }
    }
    this->classDimensions = jvm::JArray<jint>(maxClass);
    this->subclasses = jvm::JArray<jint>(maxClass);
    this->classMasterBooks = jvm::JArray<jint>(maxClass);
    this->subclassBooks = jvm::JArray<jvm::JArray<jint> >(maxClass);
    jint j = 0;
    for (i = 0; i < maxClass; i++) {
        this->classDimensions[i] = VorbisSound::readBits(3) + 1;
        classNum = this->subclasses[i] = VorbisSound::readBits(2);
        if (classNum != 0) {
            this->classMasterBooks[i] = VorbisSound::readBits(8);
        }
        classNum = jvm::ishl(0x1, classNum);
        jvm::JArray<jint> books = jvm::JArray<jint>(classNum);
        this->subclassBooks[i] = books;
        for (j = 0; j < classNum; j++) {
            books[j] = VorbisSound::readBits(8) - 1;
        }
    }
    this->multiplier = VorbisSound::readBits(2) + 1;
    i = VorbisSound::readBits(4);
    classNum = 2;
    jint partition = 0;
    for (partition = 0; partition < partitionCount; partition++) {
        classNum += this->classDimensions[this->classList[partition]];
    }
    this->xList = jvm::JArray<jint>(classNum);
    this->xList[0] = 0;
    this->xList[1] = jvm::ishl(0x1, i);
    classNum = 2;
    for (partition = 0; partition < partitionCount; partition++) {
        j = this->classList[partition];
        for (jint dim = 0; dim < this->classDimensions[j]; dim++) {
            [&]() -> jint { jvm::JArray<jint> seq1 = this->xList; jint seq2 = classNum++; return seq1[seq2] = VorbisSound::readBits(i); }();
        }
    }
    if ((VorbisFloor::currentXList == nullptr) || (VorbisFloor::currentXList.length() < classNum)) {
        VorbisFloor::currentXList = jvm::JArray<jint>(classNum);
        VorbisFloor::y = jvm::JArray<jint>(classNum);
        VorbisFloor::step2Flag = jvm::JArray<jboolean>(classNum);
    }
}

VorbisFloor::~VorbisFloor() {
}

// client!ie.a ([II)I
jint VorbisFloor::lowNeighbour(jvm::JArray<jint> xList, jint index) {
    jint targetX = xList[index];
    jint result = -1;
    jint bestX = JINT_MIN;
    for (jint i = 0; i < index; i++) {
        jint x = xList[i];
        if (x < targetX && x > bestX) {
            result = i;
            bestX = x;
        }
    }
    return result;
}

// client!ie.b ([II)I
jint VorbisFloor::highNeighbour(jvm::JArray<jint> xList, jint index) {
    jint targetX = xList[index];
    jint result = -1;
    jint bestX = 2147483647;
    for (jint i = 0; i < index; i++) {
        jint x = xList[i];
        if (x > targetX && x < bestX) {
            result = i;
            bestX = x;
        }
    }
    return result;
}

// client!ie.a (IIII[FI)V
void VorbisFloor::renderLine(jint x0, jint y0, jint x1, jint y1, jvm::JArray<jfloat> output, jint limit) {
    jint dy = y1 - y0;
    jint dx = x1 - x0;
    jint absDy = dy < 0 ? -dy : dy;
    jint slope = jvm::idiv(dy, dx);
    jint currentY = y0;
    jint error = 0;
    jint slopeAdj = dy < 0 ? slope - 1 : slope + 1;
    jint errorIncrement = absDy - (slope < 0 ? -slope : slope) * dx;
    output[x0] *= VorbisFloor::INVERSE_DB_TABLE[y0];
    if (x1 > limit) {
        x1 = limit;
    }
    for (jint x = x0 + 1; x < x1; x++) {
        error += errorIncrement;
        if (error >= dx) {
            error -= dx;
            currentY += slopeAdj;
        } else {
            currentY += slope;
        }
        output[x] *= VorbisFloor::INVERSE_DB_TABLE[currentY];
    }
}

// client!ie.a (II)V
void VorbisFloor::sort(jint low, jint high) {
    if (low >= high) {
        return;
    }
    jint pivotIdx = low;
    jint pivotX = VorbisFloor::currentXList[low];
    jint pivotY = VorbisFloor::y[low];
    jboolean pivotFlag = VorbisFloor::step2Flag[low];
    for (jint i = low + 1; i <= high; i++) {
        jint x = VorbisFloor::currentXList[i];
        if (x < pivotX) {
            VorbisFloor::currentXList[pivotIdx] = x;
            VorbisFloor::y[pivotIdx] = VorbisFloor::y[i];
            VorbisFloor::step2Flag[pivotIdx] = VorbisFloor::step2Flag[i];
            pivotIdx++;
            VorbisFloor::currentXList[i] = VorbisFloor::currentXList[pivotIdx];
            VorbisFloor::y[i] = VorbisFloor::y[pivotIdx];
            VorbisFloor::step2Flag[i] = VorbisFloor::step2Flag[pivotIdx];
        }
    }
    VorbisFloor::currentXList[pivotIdx] = pivotX;
    VorbisFloor::y[pivotIdx] = pivotY;
    VorbisFloor::step2Flag[pivotIdx] = pivotFlag;
    this->sort(low, pivotIdx - 1);
    this->sort(pivotIdx + 1, high);
}

// client!ie.a (IIIII)I
jint VorbisFloor::renderPoint(jint x0, jint y0, jint x1, jint y1, jint x) {
    jint dy = y1 - y0;
    jint dx = x1 - x0;
    jint absDy = dy < 0 ? -dy : dy;
    jint scaled = absDy * (x - x0);
    jint interpolated = jvm::idiv(scaled, dx);
    return dy < 0 ? y0 - interpolated : y0 + interpolated;
}

// client!ie.a ([FI)V
void VorbisFloor::synthesize(jvm::JArray<jfloat> output, jint blockSize) {
    jint xCount = this->xList.length();
    jint range = VorbisFloor::RANGES[this->multiplier - 1];
    VorbisFloor::step2Flag[0] = VorbisFloor::step2Flag[1] = true;
    jint i = 0;
    jint lowIdx = 0;
    jint highIdx = 0;
    jint predicted = 0;
    jint actual = 0;
    for (i = 2; i < xCount; i++) {
        lowIdx = VorbisFloor::lowNeighbour(VorbisFloor::currentXList, i);
        highIdx = VorbisFloor::highNeighbour(VorbisFloor::currentXList, i);
        predicted = this->renderPoint(VorbisFloor::currentXList[lowIdx], VorbisFloor::y[lowIdx], VorbisFloor::currentXList[highIdx], VorbisFloor::y[highIdx], VorbisFloor::currentXList[i]);
        actual = VorbisFloor::y[i];
        jint hiRoom = range - predicted;
        jint loRoom = (hiRoom < predicted ? hiRoom : predicted) << 1;
        if (actual == 0) {
            VorbisFloor::step2Flag[i] = false;
            VorbisFloor::y[i] = predicted;
        } else {
            VorbisFloor::step2Flag[lowIdx] = VorbisFloor::step2Flag[highIdx] = true;
            VorbisFloor::step2Flag[i] = true;
            if (actual >= loRoom) {
                VorbisFloor::y[i] = hiRoom > predicted ? actual + predicted - predicted : predicted - actual + hiRoom - 1;
            } else {
                VorbisFloor::y[i] = (actual & 0x1) == 0 ? predicted + actual / 2 : predicted - (actual + 1) / 2;
            }
        }
    }
    this->sort(0, xCount - 1);
    i = 0;
    lowIdx = VorbisFloor::y[0] * this->multiplier;
    for (highIdx = 1; highIdx < xCount; highIdx++) {
        if (VorbisFloor::step2Flag[highIdx]) {
            predicted = VorbisFloor::currentXList[highIdx];
            actual = VorbisFloor::y[highIdx] * this->multiplier;
            this->renderLine(i, lowIdx, predicted, actual, output, blockSize);
            if (predicted >= blockSize) {
                return;
            }
            i = predicted;
            lowIdx = actual;
        }
    }
    jfloat lastValue = VorbisFloor::INVERSE_DB_TABLE[lowIdx];
    for (predicted = i; predicted < blockSize; predicted++) {
        output[predicted] *= lastValue;
    }
}

// client!ie.b ()Z
jboolean VorbisFloor::decodePacket() {
    jboolean nonzero = VorbisSound::readBit() != 0;
    if (!nonzero) {
        return false;
    }
    jint xCount = this->xList.length();
    jint i = 0;
    for (i = 0; i < xCount; i++) {
        VorbisFloor::currentXList[i] = this->xList[i];
    }
    i = VorbisFloor::RANGES[this->multiplier - 1];
    jint bitsPerY = IntUtils::bitCount(i - 1);
    VorbisFloor::y[0] = VorbisSound::readBits(bitsPerY);
    VorbisFloor::y[1] = VorbisSound::readBits(bitsPerY);
    jint offset = 2;
    for (jint partition = 0; partition < this->classList.length(); partition++) {
        jint classId = this->classList[partition];
        jint classDim = this->classDimensions[classId];
        jint numSubclasses = this->subclasses[classId];
        jint subclassMask = (jvm::ishl(0x1, numSubclasses)) - 1;
        jint codeword = 0;
        if (numSubclasses > 0) {
            codeword = VorbisSound::codebooks[this->classMasterBooks[classId]]->decodeScalar();
        }
        for (jint dim = 0; dim < classDim; dim++) {
            jint bookNum = this->subclassBooks[classId][codeword & subclassMask];
            codeword = jvm::iushr(codeword, numSubclasses);
            [&]() -> jint { jvm::JArray<jint> seq1 = VorbisFloor::y; jint seq2 = offset++; return seq1[seq2] = bookNum >= 0 ? VorbisSound::codebooks[bookNum]->decodeScalar() : 0; }();
        }
    }
    return true;
}

// static initializers, in Java's textual order
void VorbisFloor::clinit() {
    RANGES = jvm::JArray<jint>{256, 128, 86, 64};
    INVERSE_DB_TABLE = jvm::JArray<jfloat>{1.0649863E-7f, 1.1341951E-7f, 1.2079015E-7f, 1.2863978E-7f, 1.369995E-7f, 1.459025E-7f, 1.5538409E-7f,
        1.6548181E-7f, 1.7623574E-7f, 1.8768856E-7f, 1.998856E-7f, 2.128753E-7f, 2.2670913E-7f, 2.4144197E-7f,
        2.5713223E-7f, 2.7384212E-7f, 2.9163792E-7f, 3.1059022E-7f, 3.307741E-7f, 3.5226967E-7f, 3.7516213E-7f,
        3.995423E-7f, 4.255068E-7f, 4.5315863E-7f, 4.8260745E-7f, 5.1397E-7f, 5.4737063E-7f, 5.829419E-7f, 6.208247E-7f,
        6.611694E-7f, 7.041359E-7f, 7.4989464E-7f, 7.98627E-7f, 8.505263E-7f, 9.057983E-7f, 9.646621E-7f, 1.0273513E-6f,
        1.0941144E-6f, 1.1652161E-6f, 1.2409384E-6f, 1.3215816E-6f, 1.4074654E-6f, 1.4989305E-6f, 1.5963394E-6f,
        1.7000785E-6f, 1.8105592E-6f, 1.9282195E-6f, 2.053526E-6f, 2.1869757E-6f, 2.3290977E-6f, 2.4804558E-6f,
        2.6416496E-6f, 2.813319E-6f, 2.9961443E-6f, 3.1908505E-6f, 3.39821E-6f, 3.619045E-6f, 3.8542307E-6f,
        4.1047006E-6f, 4.371447E-6f, 4.6555283E-6f, 4.958071E-6f, 5.280274E-6f, 5.623416E-6f, 5.988857E-6f, 6.3780467E-6f,
        6.7925284E-6f, 7.2339453E-6f, 7.704048E-6f, 8.2047E-6f, 8.737888E-6f, 9.305725E-6f, 9.910464E-6f, 1.0554501E-5f,
        1.1240392E-5f, 1.1970856E-5f, 1.2748789E-5f, 1.3577278E-5f, 1.4459606E-5f, 1.5399271E-5f, 1.6400005E-5f,
        1.7465769E-5f, 1.8600793E-5f, 1.9809577E-5f, 2.1096914E-5f, 2.2467912E-5f, 2.3928002E-5f, 2.5482977E-5f,
        2.7139005E-5f, 2.890265E-5f, 3.078091E-5f, 3.2781227E-5f, 3.4911533E-5f, 3.718028E-5f, 3.9596467E-5f,
        4.2169668E-5f, 4.491009E-5f, 4.7828602E-5f, 5.0936775E-5f, 5.424693E-5f, 5.7772202E-5f, 6.152657E-5f,
        6.552491E-5f, 6.9783084E-5f, 7.4317984E-5f, 7.914758E-5f, 8.429104E-5f, 8.976875E-5f, 9.560242E-5f, 1.0181521E-4f,
        1.0843174E-4f, 1.1547824E-4f, 1.2298267E-4f, 1.3097477E-4f, 1.3948625E-4f, 1.4855085E-4f, 1.5820454E-4f,
        1.6848555E-4f, 1.7943469E-4f, 1.9109536E-4f, 2.0351382E-4f, 2.167393E-4f, 2.3082423E-4f, 2.4582449E-4f,
        2.6179955E-4f, 2.7881275E-4f, 2.9693157E-4f, 3.1622787E-4f, 3.3677815E-4f, 3.5866388E-4f, 3.8197188E-4f,
        4.0679457E-4f, 4.3323037E-4f, 4.613841E-4f, 4.913675E-4f, 5.2329927E-4f, 5.573062E-4f, 5.935231E-4f,
        6.320936E-4f, 6.731706E-4f, 7.16917E-4f, 7.635063E-4f, 8.1312325E-4f, 8.6596457E-4f, 9.2223985E-4f, 9.821722E-4f,
        0.0010459992f, 0.0011139743f, 0.0011863665f, 0.0012634633f, 0.0013455702f, 0.0014330129f, 0.0015261382f,
        0.0016253153f, 0.0017309374f, 0.0018434235f, 0.0019632196f, 0.0020908006f, 0.0022266726f, 0.0023713743f,
        0.0025254795f, 0.0026895993f, 0.0028643848f, 0.0030505287f, 0.003248769f, 0.0034598925f, 0.0036847359f,
        0.0039241905f, 0.0041792067f, 0.004450795f, 0.004740033f, 0.005048067f, 0.0053761187f, 0.005725489f,
        0.0060975635f, 0.0064938175f, 0.0069158226f, 0.0073652514f, 0.007843887f, 0.008353627f, 0.008896492f,
        0.009474637f, 0.010090352f, 0.01074608f, 0.011444421f, 0.012188144f, 0.012980198f, 0.013823725f, 0.014722068f,
        0.015678791f, 0.016697686f, 0.017782796f, 0.018938422f, 0.020169148f, 0.021479854f, 0.022875736f, 0.02436233f,
        0.025945531f, 0.027631618f, 0.029427277f, 0.031339627f, 0.03337625f, 0.035545226f, 0.037855156f, 0.0403152f,
        0.042935107f, 0.045725275f, 0.048696756f, 0.05186135f, 0.05523159f, 0.05882085f, 0.062643364f, 0.06671428f,
        0.07104975f, 0.075666964f, 0.08058423f, 0.08582105f, 0.09139818f, 0.097337745f, 0.1036633f, 0.11039993f,
        0.11757434f, 0.12521498f, 0.13335215f, 0.14201812f, 0.15124726f, 0.16107617f, 0.1715438f, 0.18269168f,
        0.19456401f, 0.20720787f, 0.22067343f, 0.23501402f, 0.25028655f, 0.26655158f, 0.28387362f, 0.3023213f,
        0.32196787f, 0.34289113f, 0.36517414f, 0.3889052f, 0.41417846f, 0.44109413f, 0.4697589f, 0.50028646f,
        0.53279793f, 0.5674221f, 0.6042964f, 0.64356697f, 0.6853896f, 0.72993004f, 0.777365f, 0.8278826f, 0.88168305f,
        0.9389798f, 1.0f};
}


} // namespace rt4
