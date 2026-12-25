#include "net/BrokenOutputStream.h"

#include "jvm/JavaExternals.h"

namespace rt4 {

void BrokenOutputStream::write(int b) {
    throw jvm::IOException();
}

} // namespace rt4
