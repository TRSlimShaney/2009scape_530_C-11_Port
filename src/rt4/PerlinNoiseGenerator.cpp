#include "rt4/PerlinNoiseGenerator.h"

#include <cmath>

#include "rt4/MonochromeImageCache.h"
#include "rt4/RandomUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

PerlinNoiseGenerator::PerlinNoiseGenerator(int seed, int octaveCount, int scaleX, int scaleY, int scaleZ) {
    permutations = jvm::JArray<int16_t>(512);
    this->scaleY = scaleY;
    this->octaveCount = octaveCount;
    this->seed = seed;
    this->scaleZ = scaleZ;
    this->scaleX = scaleX;
    initAmplitudes();
    initPermutations();
}

PerlinNoiseGenerator::~PerlinNoiseGenerator() {
}

int PerlinNoiseGenerator::gradient(int x, int y, int z, int hash) {
    int h = hash & 0xF;
    int v = h >= 4 ? ((h == 12) || (h == 14) ? x : y) : z;
    int u = h < 8 ? x : z;
    return ((h & 0x1) == 0 ? u : -u) + ((h & 0x2) == 0 ? v : -v);
}

void PerlinNoiseGenerator::generate() {
    jvm::JArray<int> xCoords = jvm::JArray<int>(64);
    jvm::JArray<int> yCoords = jvm::JArray<int>(64);
    jvm::JArray<int> zCoords = jvm::JArray<int>(64);
    int i = 0;
    for (i = 0; i < 64; i++) {
        xCoords[i] = (i << 12) / 64;
    }
    for (i = 0; i < 64; i++) {
        yCoords[i] = (i << 12) / 64;
    }
    for (i = 0; i < 64; i++) {
        zCoords[i] = (i << 12) / 64;
    }
    resetState();
    for (int iz = 0; iz < 64; iz++) {
        for (int iy = 0; iy < 64; iy++) {
            for (int ix = 0; ix < 64; ix++) {
                for (int octave = 0; octave < octaveCount; octave++) {
                    i = amplitudes[octave] << 12;
                    int xBound = (scaleX * i) >> 12;
                    int scaledZ = (i * zCoords[iz]) >> 12;
                    int yBound = (i * scaleY) >> 12;
                    int zProduct = scaledZ * scaleZ;
                    int zBound = (i * scaleZ) >> 12;
                    int scaledX = (xCoords[ix] * i) >> 12;
                    int xProduct = scaledX * scaleX;
                    int gridX = xProduct >> 12;
                    int fracX = xProduct & 0xFFF;
                    int gridZ = zProduct >> 12;
                    int fracXm = fracX - 4096;
                    int gridX1 = gridX + 1;
                    int gridZ1 = gridZ + 1;
                    int scaledY = (yCoords[iy] * i) >> 12;
                    int smoothX = MonochromeImageCache::smoothstepLookup[fracX];
                    int yProduct = scaledY * scaleY;
                    int permZ = gridZ & 0xFF;
                    int permX = gridX & 0xFF;
                    if (zBound <= gridZ1) {
                        gridZ1 = 0;
                    } else {
                        gridZ1 &= 0xFF;
                    }
                    int gridY = yProduct >> 12;
                    int16_t permPZ = permutations[permZ];
                    int16_t permPZ1 = permutations[gridZ1];
                    int gridY1 = gridY + 1;
                    if (yBound > gridY1) {
                        gridY1 &= 0xFF;
                    } else {
                        gridY1 = 0;
                    }
                    scaledY = yProduct & 0xFFF;
                    int16_t permPZ1Y1 = permutations[gridY1 + permPZ1];
                    scaledZ = zProduct & 0xFFF;
                    gridY &= 0xFF;
                    int smoothZ = MonochromeImageCache::smoothstepLookup[scaledZ];
                    int16_t permPZ1Y = permutations[gridY + permPZ1];
                    int16_t permPZY = permutations[permPZ + gridY];
                    if (xBound <= gridX1) {
                        gridX1 = 0;
                    } else {
                        gridX1 &= 0xFF;
                    }
                    int fracYm = scaledY - 4096;
                    int smoothY = MonochromeImageCache::smoothstepLookup[scaledY];
                    int fracZm = scaledZ - 4096;
                    int16_t permPZY1 = permutations[permPZ + gridY1];
                    int g000 = gradient(fracX, scaledZ, scaledY, (int)permutations[permPZY + permX]);
                    int g100 = gradient(fracXm, scaledZ, scaledY, (int)permutations[gridX1 + permPZY]);
                    int interpX0 = g000 + ((smoothX * (g100 - g000)) >> 12);
                    int g010 = gradient(fracX, scaledZ, fracYm, (int)permutations[permPZY1 + permX]);
                    int g110 = gradient(fracXm, scaledZ, fracYm, (int)permutations[gridX1 + permPZY1]);
                    int interpX1 = g010 + ((smoothX * (g110 - g010)) >> 12);
                    int interpXY0 = (((interpX1 - interpX0) * smoothY) >> 12) + interpX0;
                    int g001 = gradient(fracX, fracZm, scaledY, (int)permutations[permX + permPZ1Y]);
                    int g101 = gradient(fracXm, fracZm, scaledY, (int)permutations[gridX1 + permPZ1Y]);
                    int interpX2 = ((smoothX * (g101 - g001)) >> 12) + g001;
                    int g011 = gradient(fracX, fracZm, fracYm, (int)permutations[permX + permPZ1Y1]);
                    int g111 = gradient(fracXm, fracZm, fracYm, (int)permutations[gridX1 + permPZ1Y1]);
                    int interpX3 = g011 + (((g111 - g011) * smoothX) >> 12);
                    int interpXY1 = interpX2 + (((interpX3 - interpX2) * smoothY) >> 12);
                    accumulate((((interpXY1 - interpXY0) * smoothZ) >> 12) + interpXY0, octave);
                }
                finishSample();
            }
        }
    }
}

void PerlinNoiseGenerator::initAmplitudes() {
    amplitudes = jvm::JArray<int16_t>(octaveCount);
    for (int i = 0; i < octaveCount; i++) {
        amplitudes[i] = (int16_t)jvm::d2i(std::pow(2.0, (double)i));
    }
}

void PerlinNoiseGenerator::initPermutations() {
    jvm::Ref<jvm::JRandom> rng = jvm::jnew<jvm::JRandom>((int64_t)seed);
    int i = 0;
    for (i = 0; i < 255; i++) {
        permutations[i] = (int16_t)i;
    }
    for (i = 0; i < 255; i++) {
        int remaining = 255 - i;
        int swapIdx = RandomUtils::nextInt(remaining, rng);
        int16_t temp = permutations[swapIdx];
        permutations[swapIdx] = permutations[remaining];
        permutations[remaining] = permutations[remaining + 256] = temp;
    }
}

} // namespace rt4
