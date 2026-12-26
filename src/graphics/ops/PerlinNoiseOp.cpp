#include "graphics/ops/PerlinNoiseOp.h"

#include <cmath>
#include <cstdint>
#include <vector>

#include "core/Errors.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"

namespace rt4 {

void PerlinNoiseOp::decode(int parameter, Buffer& data) {
    switch (parameter) {
        case 0: aroundMiddle = data.g1() == 1; break;
        case 1: octaveCount = data.g1(); break;
        case 2:
            persistence = data.g2b();
            if (persistence < 0) {
                amplitudes_.resize(octaveCount);
                for (int16_t& amplitude : amplitudes_) amplitude = (int16_t)data.g2b();
            }
            break;
        case 3: frequencyX = frequencyY = data.g1(); break;
        case 4: seed = data.g1(); break;
        case 5: frequencyX = data.g1(); break;
        case 6: frequencyY = data.g1(); break;
    }
}

namespace {
bool isNoticeable(int amplitude) { return amplitude > 8 || amplitude < -8; }
}

void PerlinNoiseOp::prepare() {
    permutation_ = &noisePermutation(seed);
    if (persistence > 0) {
        amplitudes_.resize(octaveCount);
        for (int i = 0; i < octaveCount; i++) {
            amplitudes_[i] = (int16_t)truncToInt(std::pow((double)((float)persistence / 4096.0f), (double)i) * 4096.0);
        }
    }
    if ((int)amplitudes_.size() != octaveCount) throw Error("Perlin noise without its amplitudes");
    frequencies_.resize(octaveCount);
    for (int i = 0; i < octaveCount; i++) frequencies_[i] = (int16_t)truncToInt(std::pow(2.0, (double)i));
    while (octaveCount > 1 && !isNoticeable(amplitudes_[octaveCount - 1])) octaveCount--;
}

namespace {

inline int gradient(int hash, int x, int y) { return (hash & 1 ? -x : x) + (hash & 2 ? -y : y); }
inline int mix(int from, int to, int part) { return from + (((to - from) * part) >> 12); }

} // namespace

void PerlinNoiseOp::drawRow(const TextureSize& size, int y, int* out) const {
    const std::vector<int8_t>& permutation = *permutation_;
    for (int octave = 0; octave < octaveCount; octave++) {
        const int amplitude = amplitudes_[octave];
        if (octaveCount > 1 && !isNoticeable(amplitude)) continue;
        const int scale = frequencies_[octave] << 12;
        const int cellsX = (Wrapping(frequencyX) * scale) >> 12, cellsY = (Wrapping(frequencyY) * scale) >> 12;
        const int yPosition = (Wrapping(frequencyY * size.y[y]) * scale) >> 12;
        const int cellY = yPosition >> 12;
        const int above = permutation[cellY & 0xFF] & 0xFF;
        const int below = permutation[(cellY + 1 >= cellsY ? 0 : cellY + 1) & 0xFF] & 0xFF;
        const int dy = yPosition & 0xFFF, smoothY = smoothstep4096(dy);
        for (int i = 0; i < size.width; i++) {
            const int xPosition = (Wrapping(frequencyX * size.x[i]) * scale) >> 12;
            const int cellX = xPosition >> 12;
            const int left = cellX & 0xFF, right = (cellX + 1 >= cellsX ? 0 : cellX + 1) & 0xFF;
            const int dx = xPosition & 0xFFF, smoothX = smoothstep4096(dx);
            const int top = mix(gradient(permutation[left + above], dx, dy), gradient(permutation[right + above], dx - 4096, dy), smoothX);
            const int bottom = mix(gradient(permutation[left + below], dx, dy - 4096), gradient(permutation[right + below], dx - 4096, dy - 4096), smoothX);
            const int noise = (amplitude * mix(top, bottom, smoothY)) >> 12;
            // A row given up for this one is still in there; only the first octave replaces it.
            out[i] = octave == 0 ? noise : out[i] + noise;
        }
    }
    if (aroundMiddle) {
        for (int i = 0; i < size.width; i++) out[i] = (out[i] >> 1) + 2048;
    }
}

void PerlinNoiseOp::draw(int y, int* out) { drawRow(size(), y, out); }

} // namespace rt4
