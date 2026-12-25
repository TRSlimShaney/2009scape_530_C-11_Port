#ifndef RT4_JS5COMPRESSION_H
#define RT4_JS5COMPRESSION_H

#include "jvm/jvm.h"

namespace rt4 {

class GzipDecompressor;

class Js5Compression : public jvm::JObject {
public:
    static jvm::Ref<GzipDecompressor> GZIP_DECOMPRESSOR;
    static constexpr int MAX_LENGTH = 0;

    Js5Compression();
    virtual ~Js5Compression();

    static jvm::JArray<int8_t> uncompress(jvm::JArray<int8_t> in);

    static void clinit();
};

} // namespace rt4

#endif
