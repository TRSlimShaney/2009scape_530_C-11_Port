#include "rt4/SynthFilter.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/SynthEnvelope.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::JArray<jvm::JArray<int> > SynthFilter::coefficients;
jvm::JArray<jvm::JArray<float> > SynthFilter::floatingCoefficients;
float SynthFilter::floatingInverseA0;
int SynthFilter::inverseA0;

SynthFilter::SynthFilter() {
    pairs = jvm::JArray<int>(2);
    gain = jvm::newArray3D<int>(2, 2, 4);
    octaves = jvm::newArray3D<int>(2, 2, 4);
    inverseGain = jvm::JArray<int>(2);
}

SynthFilter::~SynthFilter() {
}

float SynthFilter::getOctavePhase(float pitch) {
    float freq = (float)std::pow(2.0, (double)pitch) * 32.703197f;
    return freq * 3.1415927f / 11025.0f;
}

void SynthFilter::decode(jvm::Ref<Buffer> buf, jvm::Ref<SynthEnvelope> envelope) {
    int pairByte = buf->g1();
    pairs[0] = pairByte >> 4;
    pairs[1] = pairByte & 0xF;
    if (pairByte == 0) {
        inverseGain[0] = inverseGain[1] = 0;
        return;
    }
    inverseGain[0] = buf->g2();
    inverseGain[1] = buf->g2();
    int flags = buf->g1();
    int channel = 0;
    int pair = 0;
    for (channel = 0; channel < 2; channel++) {
        for (pair = 0; pair < pairs[channel]; pair++) {
            octaves[channel][0][pair] = buf->g2();
            gain[channel][0][pair] = buf->g2();
        }
    }
    for (channel = 0; channel < 2; channel++) {
        for (pair = 0; pair < pairs[channel]; pair++) {
            if ((flags & (jvm::ishl(jvm::ishl(0x1, (channel * 4)), pair))) == 0) {
                octaves[channel][1][pair] = octaves[channel][0][pair];
                gain[channel][1][pair] = gain[channel][0][pair];
            } else {
                octaves[channel][1][pair] = buf->g2();
                gain[channel][1][pair] = buf->g2();
            }
        }
    }
    if ((flags != 0) || (inverseGain[1] != inverseGain[0])) {
        envelope->decodeStages(buf);
    }
}

int SynthFilter::compute(int channel, float t) {
    float amplitude = 0;
    if (channel == 0) {
        amplitude = (float)inverseGain[0] + (float)(inverseGain[1] - inverseGain[0]) * t;
        float db = amplitude * 0.0030517578f;
        floatingInverseA0 = (float)std::pow(0.1, (double)(db / 20.0f));
        inverseA0 = jvm::f2i((floatingInverseA0 * 65536.0f));
    }
    if (pairs[channel] == 0) {
        return 0;
    }
    amplitude = getAmplitude(channel, 0, t);
    floatingCoefficients[channel][0] = -2.0f * amplitude * (float)std::cos((double)getInterpolatedPhase(channel, 0, t));
    floatingCoefficients[channel][1] = amplitude * amplitude;
    int i = 0;
    for (i = 1; i < pairs[channel]; i++) {
        amplitude = getAmplitude(channel, i, t);
        float coeff = -2.0f * amplitude * (float)std::cos((double)getInterpolatedPhase(channel, i, t));
        float ampSq = amplitude * amplitude;
        floatingCoefficients[channel][i * 2 + 1] = floatingCoefficients[channel][i * 2 - 1] * ampSq;
        floatingCoefficients[channel][i * 2] = floatingCoefficients[channel][i * 2 - 1] * coeff + floatingCoefficients[channel][i * 2 - 2] * ampSq;
        for (int j = i * 2 - 1; j >= 2; j--) {
            floatingCoefficients[channel][j] += floatingCoefficients[channel][j - 1] * coeff + floatingCoefficients[channel][j - 2] * ampSq;
        }
        floatingCoefficients[channel][1] += floatingCoefficients[channel][0] * coeff + ampSq;
        floatingCoefficients[channel][0] += coeff;
    }
    if (channel == 0) {
        for (i = 0; i < pairs[0] * 2; i++) {
            floatingCoefficients[0][i] *= floatingInverseA0;
        }
    }
    for (i = 0; i < pairs[channel] * 2; i++) {
        coefficients[channel][i] = jvm::f2i((floatingCoefficients[channel][i] * 65536.0f));
    }
    return pairs[channel] * 2;
}

float SynthFilter::getAmplitude(int channel, int pair, float t) {
    float interpolated = (float)gain[channel][0][pair] + t * (float)(gain[channel][1][pair] - gain[channel][0][pair]);
    float db = interpolated * 0.0015258789f;
    return 1.0f - (float)std::pow(10.0, (double)(-db / 20.0f));
}

float SynthFilter::getInterpolatedPhase(int channel, int pair, float t) {
    float interpolated = (float)octaves[channel][0][pair] + t * (float)(octaves[channel][1][pair] - octaves[channel][0][pair]);
    float octave = interpolated * 1.2207031E-4f;
    return getOctavePhase(octave);
}

// static initializers, in Java's textual order
void SynthFilter::clinit() {
    coefficients = jvm::newArray2D<int>(2, 8);
    floatingCoefficients = jvm::newArray2D<float>(2, 8);
}

} // namespace rt4
