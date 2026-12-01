// rt4/FractalNoiseGenerator.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FractalNoiseGenerator.h"

#include <cmath>

#include "rt4/PerlinNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FractalNoiseGenerator -------------------------------------------------

// client!vd.<init> (IIIIIF)V
FractalNoiseGenerator::FractalNoiseGenerator(jint seed, jint width, jint height, jint octaves, jint amplitude, jfloat persistence) : PerlinNoiseGenerator(seed, width, height, octaves, amplitude) {
    this->octaveWeights = jvm::JArray<jint>(this->octaveCount);  // field initializer
    for (jint i = 0; i < this->octaveCount; i++) {
        this->octaveWeights[i] = (jint)(jshort)jvm::d2i((std::pow((jdouble)persistence, (jdouble)i) * 4096.0));
    }
}

FractalNoiseGenerator::~FractalNoiseGenerator() {
}

// client!vd.a (III)V
void FractalNoiseGenerator::accumulate(jint sample, jint octave) {
    this->accumulator += (sample * this->octaveWeights[octave]) >> 12;
}

// client!vd.a (I)V
void FractalNoiseGenerator::resetState() {
    this->writePos = 0;
    this->accumulator = 0;
}

// client!vd.a (IB)V
void FractalNoiseGenerator::writeSample(jint index, jbyte value) {
    this->output[this->writePos++] = (jbyte)(((value >> 1) & 0x7F) + 127);
}

// client!vd.a (B)V
void FractalNoiseGenerator::finishSample() {
    this->accumulator = jvm::iabs(this->accumulator);
    if (this->accumulator >= 4096) {
        this->accumulator = 4095;
    }
    this->writeSample(this->writePos++, (jbyte)(this->accumulator >> 4));
    this->accumulator = 0;
}


} // namespace rt4
