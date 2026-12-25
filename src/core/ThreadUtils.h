#ifndef RT4_THREADUTILS_H
#define RT4_THREADUTILS_H

#include <cstdint>

namespace rt4 {

class ThreadUtils {
public:
    static void sleep(int64_t millis);
};

} // namespace rt4

#endif
