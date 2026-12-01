// rt4/RidgedNoiseTexture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/RidgedNoiseTexture.h"

#include "rt4/RidgedNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- RidgedNoiseTexture ----------------------------------------------------

// client!ng.<init> ()V
RidgedNoiseTexture::RidgedNoiseTexture() : RidgedNoiseGenerator(8, 5, 8, 8, 2, 0.1f, 0.55f, 3.0f) {
}

RidgedNoiseTexture::~RidgedNoiseTexture() {
}

// client!ng.b (III)[B
jvm::JArray<jbyte> RidgedNoiseTexture::generateTexture() {
    this->textureData = jvm::JArray<jbyte>(524288);
    this->generate();
    return this->textureData;
}

// client!ng.a (IB)V
void RidgedNoiseTexture::writeSample(jint index, jbyte sample) {
    jint offset = index * 2;
    jint value = sample & 0xFF;
    jint even = offset;
    jint odd = offset + 1;
    this->textureData[even] = (jbyte)((value * 3) >> 5);
    this->textureData[odd] = (jbyte)(value >> 2);
}


} // namespace rt4
