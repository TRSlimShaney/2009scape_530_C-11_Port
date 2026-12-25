#ifndef RT4_HUFFMANCODEC_H
#define RT4_HUFFMANCODEC_H

#include "jvm/jvm.h"

namespace rt4 {

class HuffmanCodec : public Object {
public:
    Array<int> symbolTree;
    Array<int> codewords;
    Array<int8_t> bits;

    explicit HuffmanCodec(Array<int8_t> bits);

    int encode(int srcEnd, Array<int8_t> dest, Array<int8_t> src, int srcOff, int destOff);
    int decode(int destOff, int count, Array<int8_t> dest, Array<int8_t> src, int srcOff);
};

} // namespace rt4

#endif
