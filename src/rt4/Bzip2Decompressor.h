#ifndef RT4_BZIP2DECOMPRESSOR_H
#define RT4_BZIP2DECOMPRESSOR_H

#include "jvm/jvm.h"

namespace rt4 {

class Bzip2DState;

class Bzip2Decompressor : public jvm::JObject {
public:
    static Ref<Bzip2DState> state;
    static JArray<int> tt;
    static jvm::Monitor stateMonitor;  // synchronized (state) in bunzip2

    Bzip2Decompressor();
    virtual ~Bzip2Decompressor();

    static int getBits(int nBits, Ref<Bzip2DState> state);
    static void unRleObufToOutputFast(Ref<Bzip2DState> state);
    static void hbCreateDecodeTables(JArray<int> limit, JArray<int> base, JArray<int> perm, JArray<int8_t> len, int minLen, int maxLen, int alphaSize);
    static void makeMapsD(Ref<Bzip2DState> state);
    static int8_t getUchar(Ref<Bzip2DState> state);
    static void decompress(Ref<Bzip2DState> state);
    static int8_t getBit(Ref<Bzip2DState> state);
    static int bunzip2(JArray<int8_t> outBuf, int outLen, JArray<int8_t> inBuf, int inLen);

    static void clinit();
};

} // namespace rt4

#endif
