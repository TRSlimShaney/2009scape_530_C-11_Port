#include "audio/SynthFilter.h"

#include <cmath>

#include "audio/SynthEnvelope.h"
#include "core/Arithmetic.h"
#include "core/Buffer.h"
#include "core/Errors.h"

namespace rt4 {

namespace {

float between(const int (&ends)[2], float progress) { return (float)ends[0] + (float)(ends[1] - ends[0]) * progress; }

} // namespace

void SynthFilter::decode(Buffer& data, SynthEnvelope& envelope) {
    const int pairs = data.g1();
    pairs_[0] = pairs >> 4;
    pairs_[1] = pairs & 0xF;
    if (pairs_[0] > MAX_PAIRS || pairs_[1] > MAX_PAIRS) throw Error("Bad filter");
    if (pairs == 0) return;
    gains_[0] = data.g2();
    gains_[1] = data.g2();
    const int moving = data.g1();  // a bit for each pair; the second side starts at bit 4
    for (int end = 0; end < 2; end++) {
        for (int side = 0; side < 2; side++) {
            for (int pair = 0; pair < pairs_[side]; pair++) {
                if (end == 0 || (moving & (1 << (side * 4 + pair))) != 0) {
                    frequencies_[side][end][pair] = data.g2();
                    radii_[side][end][pair] = data.g2();
                } else {
                    frequencies_[side][end][pair] = frequencies_[side][0][pair];
                    radii_[side][end][pair] = radii_[side][0][pair];
                }
            }
        }
    }
    if (moving != 0 || gains_[1] != gains_[0]) envelope.decodePoints(data);
}

float SynthFilter::radiusAt(int side, int pair, float progress) const {
    const int ends[2] = {radii_[side][0][pair], radii_[side][1][pair]};
    const float decibels = between(ends, progress) * 0.0015258789f;
    return 1.0f - (float)std::pow(10.0, (double)(-decibels / 20.0f));
}

float SynthFilter::angleAt(int side, int pair, float progress) const {
    const int ends[2] = {frequencies_[side][0][pair], frequencies_[side][1][pair]};
    const float octave = between(ends, progress) * 1.2207031E-4f;
    const float frequency = (float)std::pow(2.0, (double)octave) * 32.703197f;  // from C1 up
    return frequency * 3.1415927f / 11025.0f;
}

void SynthFilter::compute(float progress) {
    const float decibels = between(gains_, progress) * 0.0030517578f;
    const float gain = (float)std::pow(0.1, (double)(decibels / 20.0f));
    fixedGain_ = truncToInt(gain * 65536.0f);
    for (int side = 0; side < 2; side++) {
        // Multiplies the polynomials of all pairs: 1 + linear * x + square * x^2.
        float product[2 * MAX_PAIRS + 1] = {1.0f};
        for (int pair = 0; pair < pairs_[side]; pair++) {
            const float radius = radiusAt(side, pair, progress);
            const float linear = -2.0f * radius * (float)std::cos((double)angleAt(side, pair, progress));
            const float square = radius * radius;
            const int degree = 2 * pair + 2;
            product[degree] = product[degree - 2] * square;
            if (pair > 0) product[degree - 1] = product[degree - 2] * linear + product[degree - 3] * square;
            for (int i = degree - 2; i >= 2; i--) product[i] += product[i - 1] * linear + product[i - 2] * square;
            product[1] += linear;
        }
        for (int i = 0; i < count(side); i++) {
            factors_[side][i] = truncToInt((side == 0 ? product[i + 1] * gain : product[i + 1]) * 65536.0f);
        }
    }
}

} // namespace rt4
