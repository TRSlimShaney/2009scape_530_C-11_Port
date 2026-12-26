#include "graphics/NoiseVolumes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "core/Arithmetic.h"
#include "core/IntUtils.h"
#include "graphics/ops/TextureOp.h"

namespace rt4 {

namespace {

const int OCTAVES = 5;

int gradient(int x, int y, int z, int hash) {
    const int h = hash & 15;
    const int u = h < 8 ? x : z;
    const int v = h < 4 ? z : h == 12 || h == 14 ? x : y;
    return (h & 1 ? -u : u) + (h & 2 ? -v : v);
}

int mix(int from, int to, int part) { return from + (((to - from) * part) >> 12); }

// Where a picture, row or column is in the cells of an octave
struct Position {
    Position(int index, int frequency, int octave) {
        const int scaled = ((index << 12) / NoiseVolumes::SIZE << octave) * frequency;
        const int cell = scaled >> 12;
        low = cell & 0xFF;
        high = cell + 1 >= frequency << octave ? 0 : (cell + 1) & 0xFF;
        part = scaled & 0xFFF;
        smooth = smoothstep4096(part);
    }
    int low, high, part, smooth;
};

// Calls sample(noise) for each octave of each pixel in turn.
template <typename Sample>
void forEachOctave(int seed, int frequencyX, int frequencyY, int frequencyZ, Sample sample) {
    const std::vector<int8_t>& permutation = noisePermutation(seed);
    const auto hash = [&permutation](int at) { return permutation[at] & 0xFF; };
    std::vector<Position> columns;
    for (int i = 0; i < NoiseVolumes::SIZE * OCTAVES; i++) columns.emplace_back(i / OCTAVES, frequencyX, i % OCTAVES);
    for (int picture = 0; picture < NoiseVolumes::SIZE; picture++) {
        for (int row = 0; row < NoiseVolumes::SIZE; row++) {
            struct { int y, z, smoothY, smoothZ, hashes[4]; } octaves[OCTAVES];
            for (int i = 0; i < OCTAVES; i++) {
                const Position y(row, frequencyY, i), z(picture, frequencyZ, i);
                const int nearZ = hash(z.low), farZ = hash(z.high);
                octaves[i] = {y.part, z.part, y.smooth, z.smooth, {hash(nearZ + y.low), hash(nearZ + y.high), hash(farZ + y.low), hash(farZ + y.high)}};
            }
            for (int column = 0; column < NoiseVolumes::SIZE; column++) {
                for (int i = 0; i < OCTAVES; i++) {
                    const Position& x = columns[column * OCTAVES + i];
                    const auto& octave = octaves[i];
                    const auto edge = [&](int y, int z, int hashes) {
                        return mix(gradient(x.part, z, y, hash(hashes + x.low)), gradient(x.part - 4096, z, y, hash(hashes + x.high)), x.smooth);
                    };
                    const int y = octave.y, z = octave.z;
                    const int nearSide = mix(edge(y, z, octave.hashes[0]), edge(y - 4096, z, octave.hashes[1]), octave.smoothY);
                    const int farSide = mix(edge(y, z - 4096, octave.hashes[2]), edge(y - 4096, z - 4096, octave.hashes[3]), octave.smoothY);
                    sample(i, mix(nearSide, farSide, octave.smoothZ));
                }
            }
        }
    }
}

} // namespace

Array<int8_t> NoiseVolumes::makeRidges() {
    const int threshold = truncToInt(0.55f * 4096.0f), decay = truncToInt(3.0f * 4096.0f);
    const int gain = truncToInt(std::pow(0.5, (double)-0.1f) * 4096.0);
    Array<int8_t> pixels(SIZE * SIZE * SIZE * 2);
    int8_t* out = pixels.data();
    int ridge = 0, sum = 0, gainNow = 0;
    forEachOctave(8, 8, 8, 2, [&](int octave, int noise) {
        // Highest where the noise is around 0; each octave shows where the one before is high.
        const int weight = octave == 0 ? 4096 : ints::clamp((decay * ridge) >> 12, 0, 4096);
        ridge = threshold - std::abs(noise);
        ridge = (((ridge * ridge) >> 12) * weight) >> 12;
        if (octave == 0) {
            sum = ridge;
            gainNow = gain;
        } else {
            sum += (gainNow * ridge) >> 12;
            gainNow = (gain * gainNow) >> 12;
        }
        if (octave == OCTAVES - 1) {
            const int value = ints::clamp(sum >> 4, 0, 255);
            *out++ = (int8_t)((value * 3) >> 5);
            *out++ = (int8_t)(value >> 2);
        }
    });
    return pixels;
}

Array<int8_t> NoiseVolumes::makeStreaks() {
    int weights[OCTAVES];
    for (int i = 0; i < OCTAVES; i++) weights[i] = truncToInt(std::pow((double)0.45f, (double)i) * 4096.0);
    Array<int8_t> pixels(SIZE * SIZE * SIZE * 2);
    int8_t* out = pixels.data();
    int sum = 0;
    forEachOctave(12, 16, 2, 2, [&](int octave, int noise) {
        sum += (noise * weights[octave]) >> 12;
        if (octave == OCTAVES - 1) {
            const int8_t value = (int8_t)(std::min(std::abs(sum), 4095) >> 4);
            out[0] = out[1] = (int8_t)(((value >> 1) & 0x7F) + 127);
            out += 2;
            sum = 0;
        }
    });
    return pixels;
}

} // namespace rt4
