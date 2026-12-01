// rt4/Bzip2Decompressor.java -> C++11. Hand-ported.
#ifndef RT4_BZIP2DECOMPRESSOR_H
#define RT4_BZIP2DECOMPRESSOR_H

#include "jvm/jvm.h"

namespace rt4 {

class Bzip2DState;

class Bzip2Decompressor : public jvm::JObject {  // Java class
public:
    static jvm::Ref<Bzip2DState> state;  // client!oc.a Lclient!bb;
    static jvm::JArray<jint> tt;  // client!s.a [I
    static jvm::Monitor stateMonitor;  // synchronized (state) in bunzip2

    Bzip2Decompressor();
    virtual ~Bzip2Decompressor();

    static jint getBits(jint nBits, jvm::Ref<Bzip2DState> state);  // client!oc.a (ILclient!bb;)I
    static void unRleObufToOutputFast(jvm::Ref<Bzip2DState> state);  // client!oc.a (Lclient!bb;)V
    static void hbCreateDecodeTables(jvm::JArray<jint> limit, jvm::JArray<jint> base, jvm::JArray<jint> perm, jvm::JArray<jbyte> len, jint minLen, jint maxLen, jint alphaSize);  // client!oc.a ([I[I[I[BIII)V
    static void makeMapsD(jvm::Ref<Bzip2DState> state);  // client!oc.b (Lclient!bb;)V
    static jbyte getUchar(jvm::Ref<Bzip2DState> state);  // client!oc.c (Lclient!bb;)B
    static void decompress(jvm::Ref<Bzip2DState> state);  // client!oc.d (Lclient!bb;)V
    static jbyte getBit(jvm::Ref<Bzip2DState> state);  // client!oc.e (Lclient!bb;)B
    static jint bunzip2(jvm::JArray<jbyte> outBuf, jint outLen, jvm::JArray<jbyte> inBuf, jint inLen);  // client!oc.a ([BI[BII)I

    static void clinit();
};

} // namespace rt4

#endif
