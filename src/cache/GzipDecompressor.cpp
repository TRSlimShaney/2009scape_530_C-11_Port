#include "cache/GzipDecompressor.h"

#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

GzipDecompressor::GzipDecompressor() : GzipDecompressor(-1, 1000000, 1000000) {
}

GzipDecompressor::GzipDecompressor(int windowBits, int inputBufferSize, int outputBufferSize) {
}

GzipDecompressor::~GzipDecompressor() = default;

void GzipDecompressor::decompress(JArray<int8_t> output, Ref<Buffer> input) {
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
