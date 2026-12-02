// rt4/PcmResampler.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/PcmResampler.h"

#include <cmath>

#include "rt4/GlobalConfig.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- PcmResampler ----------------------------------------------------------

// client!vj.<init> (II)V
PcmResampler::PcmResampler(jint srcRate, jint destRate) {
    if (destRate != srcRate) {
        jint divisor = PcmResampler::gcd(destRate, srcRate);
        jint upFactor = jvm::idiv(destRate, divisor);
        this->outputRate = upFactor;
        jint downFactor = jvm::idiv(srcRate, divisor);
        this->filterCoefficients = jvm::newArray2D<jint>(downFactor, 14);
        this->inputRate = downFactor;
        for (jint phase = 0; phase < downFactor; phase++) {
            jvm::JArray<jint> coeffs = this->filterCoefficients[phase];
            jdouble center = (jdouble)phase / (jdouble)downFactor + 6.0;
            jdouble gain = (jdouble)upFactor / (jdouble)downFactor;
            jint lo = jvm::d2i(std::floor(center + 1.0 - 7.0));
            jint hi = jvm::d2i(std::ceil(center + 7.0));
            if (lo < 0) {
                lo = 0;
            }
            if (hi > 14) {
                hi = 14;
            }
            while (lo < hi) {
                jdouble x = ((jdouble)lo - center) * 3.141592653589793;
                jdouble sinc = gain;
                if ((-(1.0E-4) > x) || (x > 1.0E-4)) {
                    sinc = gain * (std::sin(x) / x);
                }
                sinc *= std::cos(((jdouble)lo - center) * 0.2243994752564138) * 0.46 + 0.54;
                coeffs[lo] = jvm::d2i(std::floor(sinc * 65536.0 + 0.5));
                lo++;
            }
        }
    }
}

PcmResampler::~PcmResampler() {
}

// client!og.a (III)I
jint PcmResampler::gcd(jint a, jint b) {
    if (a > GlobalConfig::AUDIO_SAMPLE_RATE) {
        b = a;
        a = GlobalConfig::AUDIO_SAMPLE_RATE;
    }
    while (a != 0) {
        jint remainder = jvm::irem(b, a);
        b = a;
        a = remainder;
    }
    return b;
}

// client!vj.a ([BB)[B
jvm::JArray<jbyte> PcmResampler::resample(jvm::JArray<jbyte> samples) {
    if (this->filterCoefficients != nullptr) {
        jint outLen = (jint)(jvm::ldiv((jlong)samples.length() * (jlong)this->outputRate, (jlong)this->inputRate)) + 14;
        jvm::JArray<jint> accum = jvm::JArray<jint>(outLen);
        jint outPos = 0;
        jint phase = 0;
        jint i = 0;
        for (i = 0; i < samples.length(); i++) {
            jvm::JArray<jint> coeffs = this->filterCoefficients[phase];
            jbyte sample = samples[i];
            jint j = 0;
            for (j = 0; j < 14; j++) {
                accum[outPos + j] += coeffs[j] * sample;
            }
            phase += this->outputRate;
            j = jvm::idiv(phase, this->inputRate);
            outPos += j;
            phase -= j * this->inputRate;
        }
        samples = jvm::JArray<jbyte>(outLen);
        for (i = 0; i < outLen; i++) {
            jint clamped = (accum[i] + 32768) >> 16;
            if (clamped < -128) {
                samples[i] = (jbyte)-128;
            } else if (clamped <= 127) {
                samples[i] = (jbyte)clamped;
            } else {
                samples[i] = (jbyte)127;
            }
        }
    }
    return samples;
}

// client!vj.a (IB)I
jint PcmResampler::scaleRate(jint rate) {
    if (this->filterCoefficients != nullptr) {
        rate = (jint)(jvm::ldiv((jlong)this->outputRate * (jlong)rate, (jlong)this->inputRate));
    }
    return rate;
}

// client!vj.a (ZI)I
jint PcmResampler::scalePosition(jint position) {
    if (this->filterCoefficients != nullptr) {
        position = (jint)(jvm::ldiv((jlong)this->outputRate * (jlong)position, (jlong)this->inputRate)) + 6;
    }
    return position;
}


} // namespace rt4
