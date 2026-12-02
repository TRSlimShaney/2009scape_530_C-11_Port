// rt4/SynthFilter.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/SynthFilter.h"

#include <cmath>

#include "rt4/Buffer.h"
#include "rt4/SynthEnvelope.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- SynthFilter -----------------------------------------------------------

jvm::JArray<jvm::JArray<jint> > SynthFilter::coefficients;
jvm::JArray<jvm::JArray<jfloat> > SynthFilter::floatingCoefficients;
jfloat SynthFilter::floatingInverseA0;
jint SynthFilter::inverseA0;

SynthFilter::SynthFilter() {
    this->pairs = jvm::JArray<jint>(2);  // field initializer
    this->gain = jvm::newArray3D<jint>(2, 2, 4);  // field initializer
    this->octaves = jvm::newArray3D<jint>(2, 2, 4);  // field initializer
    this->inverseGain = jvm::JArray<jint>(2);  // field initializer
}

SynthFilter::~SynthFilter() {
}

// client!nl.a (F)F
jfloat SynthFilter::getOctavePhase(jfloat pitch) {
    jfloat freq = (jfloat)std::pow(2.0, (jdouble)pitch) * 32.703197f;
    return freq * 3.1415927f / 11025.0f;
}

// client!nl.a (Lclient!wa;Lclient!ff;)V
void SynthFilter::decode(jvm::Ref<Buffer> buf, jvm::Ref<SynthEnvelope> envelope) {
    jint pairByte = buf->g1();
    this->pairs[0] = pairByte >> 4;
    this->pairs[1] = pairByte & 0xF;
    if (pairByte == 0) {
        this->inverseGain[0] = this->inverseGain[1] = 0;
        return;
    }
    this->inverseGain[0] = buf->g2();
    this->inverseGain[1] = buf->g2();
    jint flags = buf->g1();
    jint channel = 0;
    jint pair = 0;
    for (channel = 0; channel < 2; channel++) {
        for (pair = 0; pair < this->pairs[channel]; pair++) {
            this->octaves[channel][0][pair] = buf->g2();
            this->gain[channel][0][pair] = buf->g2();
        }
    }
    for (channel = 0; channel < 2; channel++) {
        for (pair = 0; pair < this->pairs[channel]; pair++) {
            if ((flags & (jvm::ishl(jvm::ishl(0x1, (channel * 4)), pair))) == 0) {
                this->octaves[channel][1][pair] = this->octaves[channel][0][pair];
                this->gain[channel][1][pair] = this->gain[channel][0][pair];
            } else {
                this->octaves[channel][1][pair] = buf->g2();
                this->gain[channel][1][pair] = buf->g2();
            }
        }
    }
    if ((flags != 0) || (this->inverseGain[1] != this->inverseGain[0])) {
        envelope->decodeStages(buf);
    }
}

// client!nl.a (IF)I
jint SynthFilter::compute(jint channel, jfloat t) {
    jfloat amplitude = 0;
    if (channel == 0) {
        amplitude = (jfloat)this->inverseGain[0] + (jfloat)(this->inverseGain[1] - this->inverseGain[0]) * t;
        jfloat db = amplitude * 0.0030517578f;
        SynthFilter::floatingInverseA0 = (jfloat)std::pow(0.1, (jdouble)(db / 20.0f));
        SynthFilter::inverseA0 = jvm::f2i((SynthFilter::floatingInverseA0 * 65536.0f));
    }
    if (this->pairs[channel] == 0) {
        return 0;
    }
    amplitude = this->getAmplitude(channel, 0, t);
    SynthFilter::floatingCoefficients[channel][0] = -2.0f * amplitude * (jfloat)std::cos((jdouble)this->getInterpolatedPhase(channel, 0, t));
    SynthFilter::floatingCoefficients[channel][1] = amplitude * amplitude;
    jint i = 0;
    for (i = 1; i < this->pairs[channel]; i++) {
        amplitude = this->getAmplitude(channel, i, t);
        jfloat coeff = -2.0f * amplitude * (jfloat)std::cos((jdouble)this->getInterpolatedPhase(channel, i, t));
        jfloat ampSq = amplitude * amplitude;
        SynthFilter::floatingCoefficients[channel][i * 2 + 1] = SynthFilter::floatingCoefficients[channel][i * 2 - 1] * ampSq;
        SynthFilter::floatingCoefficients[channel][i * 2] = SynthFilter::floatingCoefficients[channel][i * 2 - 1] * coeff + SynthFilter::floatingCoefficients[channel][i * 2 - 2] * ampSq;
        for (jint j = i * 2 - 1; j >= 2; j--) {
            SynthFilter::floatingCoefficients[channel][j] += SynthFilter::floatingCoefficients[channel][j - 1] * coeff + SynthFilter::floatingCoefficients[channel][j - 2] * ampSq;
        }
        SynthFilter::floatingCoefficients[channel][1] += SynthFilter::floatingCoefficients[channel][0] * coeff + ampSq;
        SynthFilter::floatingCoefficients[channel][0] += coeff;
    }
    if (channel == 0) {
        for (i = 0; i < this->pairs[0] * 2; i++) {
            SynthFilter::floatingCoefficients[0][i] *= SynthFilter::floatingInverseA0;
        }
    }
    for (i = 0; i < this->pairs[channel] * 2; i++) {
        SynthFilter::coefficients[channel][i] = jvm::f2i((SynthFilter::floatingCoefficients[channel][i] * 65536.0f));
    }
    return this->pairs[channel] * 2;
}

// client!nl.a (IIF)F
jfloat SynthFilter::getAmplitude(jint channel, jint pair, jfloat t) {
    jfloat interpolated = (jfloat)this->gain[channel][0][pair] + t * (jfloat)(this->gain[channel][1][pair] - this->gain[channel][0][pair]);
    jfloat db = interpolated * 0.0015258789f;
    return 1.0f - (jfloat)std::pow(10.0, (jdouble)(-db / 20.0f));
}

// client!nl.b (IIF)F
jfloat SynthFilter::getInterpolatedPhase(jint channel, jint pair, jfloat t) {
    jfloat interpolated = (jfloat)this->octaves[channel][0][pair] + t * (jfloat)(this->octaves[channel][1][pair] - this->octaves[channel][0][pair]);
    jfloat octave = interpolated * 1.2207031E-4f;
    return SynthFilter::getOctavePhase(octave);
}

// static initializers, in Java's textual order
void SynthFilter::clinit() {
    coefficients = jvm::newArray2D<jint>(2, 8);
    floatingCoefficients = jvm::newArray2D<jfloat>(2, 8);
}


} // namespace rt4
