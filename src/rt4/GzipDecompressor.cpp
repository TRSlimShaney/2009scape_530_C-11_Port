// rt4/GzipDecompressor.java -> C++11. Hand-ported.
#include "rt4/GzipDecompressor.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- GzipDecompressor ------------------------------------------------------

// client!ha.<init> ()V
GzipDecompressor::GzipDecompressor() : GzipDecompressor(-1, 1000000, 1000000) {
}

// client!ha.<init> (III)V
GzipDecompressor::GzipDecompressor(jint windowBits, jint inputBufferSize, jint outputBufferSize) {
}

GzipDecompressor::~GzipDecompressor() {
}

// client!ha.a ([BLclient!wa;Z)V
void GzipDecompressor::decompress(jvm::JArray<jbyte> output, jvm::Ref<Buffer> input) {
    if (input->data[input->offset] != 31 || input->data[input->offset + 1] != -117) {
        throw jvm::RuntimeException("Invalid GZIP header!");
    }
    if (this->anInflater1 == nullptr) {
        this->anInflater1 = jnew<jvm::Inflater>(true);
    }
    try {
        this->anInflater1->setInput(input->data, input->offset + 10, -8 - (input->offset + 10) + input->data.length());
        this->anInflater1->inflate(output);
    } catch (const jvm::Exception&) {
        this->anInflater1->reset();
        throw jvm::RuntimeException("Invalid GZIP compressed data!");
    }
    this->anInflater1->reset();
}


} // namespace rt4
