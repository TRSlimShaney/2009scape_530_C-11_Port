// rt4/GzipDecompressor.java -> C++11. Hand-ported.
#ifndef RT4_GZIPDECOMPRESSOR_H
#define RT4_GZIPDECOMPRESSOR_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class Buffer;

// client!ha
class GzipDecompressor : public jvm::JObject {  // Java class
public:
    jvm::Ref<jvm::Inflater> anInflater1;  // client!ha.j Ljava/util/zip/Inflater;

    GzipDecompressor();  // client!ha.<init> ()V
    GzipDecompressor(jint windowBits, jint inputBufferSize, jint outputBufferSize);  // client!ha.<init> (III)V
    virtual ~GzipDecompressor();

    void decompress(jvm::JArray<jbyte> output, jvm::Ref<Buffer> input);  // client!ha.a ([BLclient!wa;Z)V
};

} // namespace rt4

#endif
