// rt4/BrokenOutputStream.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BrokenOutputStream.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BrokenOutputStream ----------------------------------------------------

BrokenOutputStream::BrokenOutputStream() {
}

BrokenOutputStream::~BrokenOutputStream() {
}

// client!vg.write (I)V
void BrokenOutputStream::write(jint b) {
    throw jvm::IOException();
}


} // namespace rt4
