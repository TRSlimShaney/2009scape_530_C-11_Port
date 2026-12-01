// rt4/IsaacRandom.java -> C++11. Hand-ported.
#ifndef RT4_ISAACRANDOM_H
#define RT4_ISAACRANDOM_H

#include "jvm/jvm.h"

namespace rt4 {

// client!ij
class IsaacRandom : public jvm::JObject {  // Java class
public:
    jint c{};  // client!ij.b I
    jint b{};  // client!ij.d I
    jint count{};  // client!ij.f I
    jvm::JArray<jint> rsl;  // client!ij.i [I
    jvm::JArray<jint> mem;  // client!ij.k [I
    jint a{};  // client!ij.l I
    static constexpr jint GOLDEN_RATIO = -1640531527;

    explicit IsaacRandom(jvm::JArray<jint> seed);  // client!ij.<init> ([I)V
    virtual ~IsaacRandom();

    void init();  // client!ij.a (Z)V
    jint getNextKey();  // client!ij.a (I)I
    void isaac();  // client!ij.b (I)V
};

} // namespace rt4

#endif
