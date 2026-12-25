#ifndef RT4_BZIP2DECOMPRESSOR_H
#define RT4_BZIP2DECOMPRESSOR_H

#include "jvm/jvm.h"

namespace rt4 {

class Bzip2DState;

class Bzip2Decompressor : public jvm::JObject {
public:
    static jvm::Ref<Bzip2DState> state;
    static jvm::JArray<int> tt;
    static jvm::Monitor stateMonitor;  // synchronized (state) in bunzip2

    Bzip2Decompressor();
    virtual ~Bzip2Decompressor();

    static int getBits(int nBits, jvm::Ref<Bzip2DState> state);
    static void unRleObufToOutputFast(jvm::Ref<Bzip2DState> state);
    static void hbCreateDecodeTables(jvm::JArray<int> limit, jvm::JArray<int> base, jvm::JArray<int> perm, jvm::JArray<int8_t> len, int minLen, int maxLen, int alphaSize);
    static void makeMapsD(jvm::Ref<Bzip2DState> state);
    static int8_t getUchar(jvm::Ref<Bzip2DState> state);
    static void decompress(jvm::Ref<Bzip2DState> state);
    static int8_t getBit(jvm::Ref<Bzip2DState> state);
    static int bunzip2(jvm::JArray<int8_t> outBuf, int outLen, jvm::JArray<int8_t> inBuf, int inLen);

    static void clinit();
};

} // namespace rt4

#endif
