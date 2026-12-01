// rt4/Cache.java -> C++11. Hand-ported.
#ifndef RT4_CACHE_H
#define RT4_CACHE_H

#include "jvm/jvm.h"

namespace rt4 {

class BufferedFile;

// client!ge
class Cache : public jvm::JObject {  // Java class
public:
    static jvm::JArray<jbyte> buffer;  // client!wc.i [B
    jvm::Ref<BufferedFile> data;  // client!ge.a Lclient!en;
    jvm::Ref<BufferedFile> index;  // client!ge.f Lclient!en;
    jint maxLen = 65000;  // client!ge.l I
    jint archive{};  // client!ge.c I

    Cache(jint archive, jvm::Ref<BufferedFile> data, jvm::Ref<BufferedFile> index, jint maxLen);  // client!ge.<init> (ILclient!en;Lclient!en;I)V
    virtual ~Cache();

    jvm::String toString();  // client!ge.toString ()Ljava/lang/String;
    jboolean write(jint group, jint len, jvm::JArray<jbyte> src);  // client!ge.a (II[BB)Z
    jvm::JArray<jbyte> read(jint group);  // client!ge.a (IB)[B
    jboolean write(jint len, jint group, jvm::JArray<jbyte> src, jboolean overwrite);  // client!ge.a (BII[BZ)Z

    static void clinit();
};

} // namespace rt4

#endif
