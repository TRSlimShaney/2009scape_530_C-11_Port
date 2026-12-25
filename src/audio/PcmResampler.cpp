#include "audio/PcmResampler.h"

#include <cmath>

#include "config/GlobalConfig.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

PcmResampler::PcmResampler(int srcRate, int destRate) {
    if (destRate != srcRate) {
        int divisor = gcd(destRate, srcRate);
        int upFactor = divide(destRate, divisor);
        outputRate = upFactor;
        int downFactor = divide(srcRate, divisor);
        filterCoefficients = newArray2D<int>(downFactor, 14);
        inputRate = downFactor;
        for (int phase = 0; phase < downFactor; phase++) {
            Array<int> coeffs = filterCoefficients[phase];
            double center = (double)phase / (double)downFactor + 6.0;
            double gain = (double)upFactor / (double)downFactor;
            int lo = truncToInt(std::floor(center + 1.0 - 7.0));
            int hi = truncToInt(std::ceil(center + 7.0));
            if (lo < 0) {
                lo = 0;
            }
            if (hi > 14) {
                hi = 14;
            }
            while (lo < hi) {
                double x = ((double)lo - center) * 3.141592653589793;
                double sinc = gain;
                if ((-(1.0E-4) > x) || (x > 1.0E-4)) {
                    sinc = gain * (std::sin(x) / x);
                }
                sinc *= std::cos(((double)lo - center) * 0.2243994752564138) * 0.46 + 0.54;
                coeffs[lo] = truncToInt(std::floor(sinc * 65536.0 + 0.5));
                lo++;
            }
        }
    }
}

int PcmResampler::gcd(int a, int b) {
    if (a > GlobalConfig::AUDIO_SAMPLE_RATE) {
        b = a;
        a = GlobalConfig::AUDIO_SAMPLE_RATE;
    }
    while (a != 0) {
        int remainder = modulo(b, a);
        b = a;
        a = remainder;
    }
    return b;
}

Array<int8_t> PcmResampler::resample(Array<int8_t> samples) {
    if (filterCoefficients != nullptr) {
        int outLen = (int)divide64((int64_t)samples.length() * (int64_t)outputRate, (int64_t)inputRate) + 14;
        Array<int> accum = Array<int>(outLen);
        int outPos = 0;
        int phase = 0;
        int i = 0;
        for (i = 0; i < samples.length(); i++) {
            Array<int> coeffs = filterCoefficients[phase];
            int8_t sample = samples[i];
            int j = 0;
            for (j = 0; j < 14; j++) {
                accum[outPos + j] += coeffs[j] * sample;
            }
            phase += outputRate;
            j = divide(phase, inputRate);
            outPos += j;
            phase -= j * inputRate;
        }
        samples = Array<int8_t>(outLen);
        for (i = 0; i < outLen; i++) {
            int clamped = (accum[i] + 32768) >> 16;
            if (clamped < -128) {
                samples[i] = (int8_t)-128;
            } else if (clamped <= 127) {
                samples[i] = (int8_t)clamped;
            } else {
                samples[i] = (int8_t)127;
            }
        }
    }
    return samples;
}

int PcmResampler::scaleRate(int rate) {
    if (filterCoefficients != nullptr) {
        rate = (int)divide64((int64_t)outputRate * (int64_t)rate, (int64_t)inputRate);
    }
    return rate;
}

int PcmResampler::scalePosition(int position) {
    if (filterCoefficients != nullptr) {
        position = (int)divide64((int64_t)outputRate * (int64_t)position, (int64_t)inputRate) + 6;
    }
    return position;
}

} // namespace rt4
