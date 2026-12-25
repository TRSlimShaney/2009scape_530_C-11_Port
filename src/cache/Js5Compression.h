#ifndef RT4_JS5COMPRESSION_H
#define RT4_JS5COMPRESSION_H

#include "jvm/jvm.h"

namespace rt4 {

class GzipDecompressor;

class Js5Compression {
public:
    static Ref<GzipDecompressor> GZIP_DECOMPRESSOR;
    static constexpr int MAX_LENGTH = 0;

    static JArray<int8_t> uncompress(JArray<int8_t> in);

    static void clinit();
};

} // namespace rt4

#endif
