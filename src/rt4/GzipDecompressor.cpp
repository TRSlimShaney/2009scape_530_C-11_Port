#include "rt4/GzipDecompressor.h"

#include "rt4/Buffer.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

GzipDecompressor::GzipDecompressor() : GzipDecompressor(-1, 1000000, 1000000) {
}

GzipDecompressor::GzipDecompressor(int windowBits, int inputBufferSize, int outputBufferSize) {
}

GzipDecompressor::~GzipDecompressor() {
}

void GzipDecompressor::decompress(jvm::JArray<int8_t> output, jvm::Ref<Buffer> input) {
    if (input->data[input->offset] != 31 || input->data[input->offset + 1] != -117) {
        throw jvm::RuntimeException("Invalid GZIP header!");
    }
    if (anInflater1 == nullptr) {
        anInflater1 = jnew<jvm::Inflater>(true);
    }
    try {
        anInflater1->setInput(input->data, input->offset + 10, -8 - (input->offset + 10) + input->data.length());
        anInflater1->inflate(output);
    } catch (const jvm::Exception&) {
        anInflater1->reset();
        throw jvm::RuntimeException("Invalid GZIP compressed data!");
    }
    anInflater1->reset();
}

} // namespace rt4
