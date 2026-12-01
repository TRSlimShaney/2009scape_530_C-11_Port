// rt4/RidgedNoiseGenerator.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/RidgedNoiseGenerator.h"

#include <cmath>

#include "rt4/PerlinNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- RidgedNoiseGenerator --------------------------------------------------

// client!we.<init> (IIIIIFFF)V
RidgedNoiseGenerator::RidgedNoiseGenerator(jint seed, jint octaves, jint freqX, jint freqY, jint freqZ, jfloat gain, jfloat threshold, jfloat decay) : PerlinNoiseGenerator(seed, octaves, freqX, freqY, freqZ) {
    this->decay = jvm::f2i((decay * 4096.0f));
    this->threshold = jvm::f2i((threshold * 4096.0f));
    this->currentWeight = this->initialWeight = jvm::d2i((std::pow(0.5, (jdouble)(-gain)) * 4096.0));
}

RidgedNoiseGenerator::~RidgedNoiseGenerator() {
}

// client!we.a (IB)V
void RidgedNoiseGenerator::writeSample(jint index, jbyte value) {
    this->output[index] = value;
}

// client!we.a (B)V
void RidgedNoiseGenerator::finishSample() {
    this->currentWeight = this->initialWeight;
    this->accumulator >>= 4;
    if (this->accumulator < 0) {
        this->accumulator = 0;
    } else if (this->accumulator > 255) {
        this->accumulator = 255;
    }
    this->writeSample(this->writePos++, (jbyte)this->accumulator);
    this->accumulator = 0;
}

// client!we.a (III)V
void RidgedNoiseGenerator::accumulate(jint noise, jint octave) {
    if (octave == 0) {
        this->weight = 4096;
        this->signal_ = this->threshold - (noise >= 0 ? noise : -noise);
        this->signal_ = (this->signal_ * this->signal_) >> 12;
        this->accumulator = this->signal_;
        return;
    }
    this->weight = (this->decay * this->signal_) >> 12;
    if (this->weight < 0) {
        this->weight = 0;
    } else if (this->weight > 4096) {
        this->weight = 4096;
    }
    this->signal_ = this->threshold - (noise >= 0 ? noise : -noise);
    this->signal_ = (this->signal_ * this->signal_) >> 12;
    this->signal_ = (this->signal_ * this->weight) >> 12;
    this->accumulator += (this->currentWeight * this->signal_) >> 12;
    this->currentWeight = (this->initialWeight * this->currentWeight) >> 12;
}

// client!we.a (I)V
void RidgedNoiseGenerator::resetState() {
    this->writePos = 0;
    this->accumulator = 0;
}


} // namespace rt4
