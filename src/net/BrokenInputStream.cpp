#include "net/BrokenInputStream.h"

#include "core/ThreadUtils.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int BrokenInputStream::read() {
    ThreadUtils::sleep(INT64_C(30000));
    return -1;
}

} // namespace rt4
