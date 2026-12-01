// rt4/Js5Compression.java -> C++11. Hand-ported.
#ifndef RT4_JS5COMPRESSION_H
#define RT4_JS5COMPRESSION_H

#include "jvm/jvm.h"

namespace rt4 {

class GzipDecompressor;

class Js5Compression : public jvm::JObject {  // Java class
public:
    static jvm::Ref<GzipDecompressor> GZIP_DECOMPRESSOR;  // client!mf.x Lclient!ha;
    static constexpr jint MAX_LENGTH = 0;  // client!kf.j I

    Js5Compression();
    virtual ~Js5Compression();

    static jvm::JArray<jbyte> uncompress(jvm::JArray<jbyte> in);  // client!ml.a (B[B)[B

    static void clinit();
};

} // namespace rt4

#endif
