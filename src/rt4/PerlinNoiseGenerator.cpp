// rt4/PerlinNoiseGenerator.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PerlinNoiseGenerator.h"

#include <cmath>

#include "rt4/MonochromeImageCache.h"
#include "rt4/RandomUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PerlinNoiseGenerator --------------------------------------------------

// client!wf.<init> (IIIII)V
PerlinNoiseGenerator::PerlinNoiseGenerator(jint seed, jint octaveCount, jint scaleX, jint scaleY, jint scaleZ) {
    this->permutations = jvm::JArray<jshort>(512);  // field initializer
    this->scaleY = scaleY;
    this->octaveCount = octaveCount;
    this->seed = seed;
    this->scaleZ = scaleZ;
    this->scaleX = scaleX;
    this->initAmplitudes();
    this->initPermutations();
}

PerlinNoiseGenerator::~PerlinNoiseGenerator() {
}

// client!se.a (IIIIZ)I
jint PerlinNoiseGenerator::gradient(jint x, jint y, jint z, jint hash) {
    jint h = hash & 0xF;
    jint v = h >= 4 ? ((h == 12) || (h == 14) ? x : y) : z;
    jint u = h < 8 ? x : z;
    return ((h & 0x1) == 0 ? u : -u) + ((h & 0x2) == 0 ? v : -v);
}

// client!wf.a (IIII)V
void PerlinNoiseGenerator::generate() {
    jvm::JArray<jint> xCoords = jvm::JArray<jint>(64);
    jvm::JArray<jint> yCoords = jvm::JArray<jint>(64);
    jvm::JArray<jint> zCoords = jvm::JArray<jint>(64);
    jint i = 0;
    for (i = 0; i < 64; i++) {
        xCoords[i] = (i << 12) / 64;
    }
    for (i = 0; i < 64; i++) {
        yCoords[i] = (i << 12) / 64;
    }
    for (i = 0; i < 64; i++) {
        zCoords[i] = (i << 12) / 64;
    }
    this->resetState();
    for (jint iz = 0; iz < 64; iz++) {
        for (jint iy = 0; iy < 64; iy++) {
            for (jint ix = 0; ix < 64; ix++) {
                for (jint octave = 0; octave < this->octaveCount; octave++) {
                    i = this->amplitudes[octave] << 12;
                    jint xBound = (this->scaleX * i) >> 12;
                    jint scaledZ = (i * zCoords[iz]) >> 12;
                    jint yBound = (i * this->scaleY) >> 12;
                    jint zProduct = scaledZ * this->scaleZ;
                    jint zBound = (i * this->scaleZ) >> 12;
                    jint scaledX = (xCoords[ix] * i) >> 12;
                    jint xProduct = scaledX * this->scaleX;
                    jint gridX = xProduct >> 12;
                    jint fracX = xProduct & 0xFFF;
                    jint gridZ = zProduct >> 12;
                    jint fracXm = fracX - 4096;
                    jint gridX1 = gridX + 1;
                    jint gridZ1 = gridZ + 1;
                    jint scaledY = (yCoords[iy] * i) >> 12;
                    jint smoothX = MonochromeImageCache::smoothstepLookup[fracX];
                    jint yProduct = scaledY * this->scaleY;
                    jint permZ = gridZ & 0xFF;
                    jint permX = gridX & 0xFF;
                    if (zBound <= gridZ1) {
                        gridZ1 = 0;
                    } else {
                        gridZ1 &= 0xFF;
                    }
                    jint gridY = yProduct >> 12;
                    jshort permPZ = this->permutations[permZ];
                    jshort permPZ1 = this->permutations[gridZ1];
                    jint gridY1 = gridY + 1;
                    if (yBound > gridY1) {
                        gridY1 &= 0xFF;
                    } else {
                        gridY1 = 0;
                    }
                    scaledY = yProduct & 0xFFF;
                    jshort permPZ1Y1 = this->permutations[gridY1 + permPZ1];
                    scaledZ = zProduct & 0xFFF;
                    gridY &= 0xFF;
                    jint smoothZ = MonochromeImageCache::smoothstepLookup[scaledZ];
                    jshort permPZ1Y = this->permutations[gridY + permPZ1];
                    jshort permPZY = this->permutations[permPZ + gridY];
                    if (xBound <= gridX1) {
                        gridX1 = 0;
                    } else {
                        gridX1 &= 0xFF;
                    }
                    jint fracYm = scaledY - 4096;
                    jint smoothY = MonochromeImageCache::smoothstepLookup[scaledY];
                    jint fracZm = scaledZ - 4096;
                    jshort permPZY1 = this->permutations[permPZ + gridY1];
                    jint g000 = PerlinNoiseGenerator::gradient(fracX, scaledZ, scaledY, (jint)this->permutations[permPZY + permX]);
                    jint g100 = PerlinNoiseGenerator::gradient(fracXm, scaledZ, scaledY, (jint)this->permutations[gridX1 + permPZY]);
                    jint interpX0 = g000 + ((smoothX * (g100 - g000)) >> 12);
                    jint g010 = PerlinNoiseGenerator::gradient(fracX, scaledZ, fracYm, (jint)this->permutations[permPZY1 + permX]);
                    jint g110 = PerlinNoiseGenerator::gradient(fracXm, scaledZ, fracYm, (jint)this->permutations[gridX1 + permPZY1]);
                    jint interpX1 = g010 + ((smoothX * (g110 - g010)) >> 12);
                    jint interpXY0 = (((interpX1 - interpX0) * smoothY) >> 12) + interpX0;
                    jint g001 = PerlinNoiseGenerator::gradient(fracX, fracZm, scaledY, (jint)this->permutations[permX + permPZ1Y]);
                    jint g101 = PerlinNoiseGenerator::gradient(fracXm, fracZm, scaledY, (jint)this->permutations[gridX1 + permPZ1Y]);
                    jint interpX2 = ((smoothX * (g101 - g001)) >> 12) + g001;
                    jint g011 = PerlinNoiseGenerator::gradient(fracX, fracZm, fracYm, (jint)this->permutations[permX + permPZ1Y1]);
                    jint g111 = PerlinNoiseGenerator::gradient(fracXm, fracZm, fracYm, (jint)this->permutations[gridX1 + permPZ1Y1]);
                    jint interpX3 = g011 + (((g111 - g011) * smoothX) >> 12);
                    jint interpXY1 = interpX2 + (((interpX3 - interpX2) * smoothY) >> 12);
                    this->accumulate((((interpXY1 - interpXY0) * smoothZ) >> 12) + interpXY0, octave);
                }
                this->finishSample();
            }
        }
    }
}

// client!wf.b (B)V
void PerlinNoiseGenerator::initAmplitudes() {
    this->amplitudes = jvm::JArray<jshort>(this->octaveCount);
    for (jint i = 0; i < this->octaveCount; i++) {
        this->amplitudes[i] = (jshort)jvm::d2i(std::pow(2.0, (jdouble)i));
    }
}

// client!wf.c (I)V
void PerlinNoiseGenerator::initPermutations() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((jlong)this->seed);
    jint i = 0;
    for (i = 0; i < 255; i++) {
        this->permutations[i] = (jshort)i;
    }
    for (i = 0; i < 255; i++) {
        jint remaining = 255 - i;
        jint swapIdx = RandomUtils::nextInt(remaining, rng);
        jshort temp = this->permutations[swapIdx];
        this->permutations[swapIdx] = this->permutations[remaining];
        this->permutations[remaining] = this->permutations[remaining + 256] = temp;
    }
}


} // namespace rt4
