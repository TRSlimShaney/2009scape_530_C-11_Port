#include "rt4/BrokenOutputStream.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

BrokenOutputStream::BrokenOutputStream() {
}

BrokenOutputStream::~BrokenOutputStream() {
}

void BrokenOutputStream::write(int b) {
    throw jvm::IOException();
}

} // namespace rt4
