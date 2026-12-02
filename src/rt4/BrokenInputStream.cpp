// rt4/BrokenInputStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BrokenInputStream.h"

#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BrokenInputStream -----------------------------------------------------

BrokenInputStream::BrokenInputStream() {
}

BrokenInputStream::~BrokenInputStream() {
}

// client!qk.read ()I
jint BrokenInputStream::read() {
    ThreadUtils::sleep(INT64_C(30000));
    return -1;
}


} // namespace rt4
