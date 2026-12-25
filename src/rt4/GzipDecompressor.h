#ifndef RT4_GZIPDECOMPRESSOR_H
#define RT4_GZIPDECOMPRESSOR_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class Buffer;

class GzipDecompressor : public jvm::JObject {
public:
    Ref<jvm::Inflater> anInflater1;

    GzipDecompressor();
    GzipDecompressor(int windowBits, int inputBufferSize, int outputBufferSize);
    virtual ~GzipDecompressor();

    void decompress(JArray<int8_t> output, Ref<Buffer> input);
};

} // namespace rt4

#endif
