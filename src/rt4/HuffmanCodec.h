#ifndef RT4_HUFFMANCODEC_H
#define RT4_HUFFMANCODEC_H

#include "jvm/jvm.h"

namespace rt4 {

class HuffmanCodec : public jvm::JObject {
public:
    JArray<int> symbolTree;
    JArray<int> codewords;
    JArray<int8_t> bits;

    explicit HuffmanCodec(JArray<int8_t> bits);
    virtual ~HuffmanCodec();

    int encode(int srcEnd, JArray<int8_t> dest, JArray<int8_t> src, int srcOff, int destOff);
    int decode(int destOff, int count, JArray<int8_t> dest, JArray<int8_t> src, int srcOff);
};

} // namespace rt4

#endif
