#ifndef RT4_INTUTILS_H
#define RT4_INTUTILS_H

#include "jvm/jvm.h"

namespace rt4 {

class IntUtils : public jvm::JObject {
public:
    IntUtils();
    virtual ~IntUtils();

    static int pow(int exponent, int base);
    static int clp2(int value);
    static int bitCount(int value);
    static int clamp(int max_, int value, int min_);
    static int bitReverse(int bits, int value);
    static int bitCountFast(int v);
    static bool isPowerOfTwo(int v);
};

} // namespace rt4

#endif
