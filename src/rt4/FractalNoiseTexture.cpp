// rt4/FractalNoiseTexture.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FractalNoiseTexture.h"

#include "rt4/FractalNoiseGenerator.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FractalNoiseTexture ---------------------------------------------------

// client!sb.<init> ()V
FractalNoiseTexture::FractalNoiseTexture() : FractalNoiseGenerator(12, 5, 16, 2, 2, 0.45f) {
}

FractalNoiseTexture::~FractalNoiseTexture() {
}

// client!sb.a (IB)V
void FractalNoiseTexture::writeSample(jint index, jbyte sample) {
    jint offset = index * 2;
    jbyte value = (jbyte)(((sample >> 1) & 0x7F) + 127);
    jint even = offset;
    jint odd = offset + 1;
    this->textureData[even] = value;
    this->textureData[odd] = value;
}

// client!sb.b (III)[B
jvm::JArray<jbyte> FractalNoiseTexture::generateTexture() {
    this->textureData = jvm::JArray<jbyte>(524288);
    this->generate();
    return this->textureData;
}


} // namespace rt4
