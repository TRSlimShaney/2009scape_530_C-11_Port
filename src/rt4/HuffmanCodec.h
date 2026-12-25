#ifndef RT4_HUFFMANCODEC_H
#define RT4_HUFFMANCODEC_H

#include "jvm/jvm.h"

namespace rt4 {

class HuffmanCodec : public jvm::JObject {
public:
    jvm::JArray<int> symbolTree;
    jvm::JArray<int> codewords;
    jvm::JArray<int8_t> bits;

    explicit HuffmanCodec(jvm::JArray<int8_t> bits);
    virtual ~HuffmanCodec();

    int encode(int srcEnd, jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff, int destOff);
    int decode(int destOff, int count, jvm::JArray<int8_t> dest, jvm::JArray<int8_t> src, int srcOff);
};

} // namespace rt4

#endif
