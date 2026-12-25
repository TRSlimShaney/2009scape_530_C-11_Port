#include "rt4/BrokenInputStream.h"

#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

BrokenInputStream::BrokenInputStream() {
}

BrokenInputStream::~BrokenInputStream() {
}

int BrokenInputStream::read() {
    ThreadUtils::sleep(INT64_C(30000));
    return -1;
}

} // namespace rt4
