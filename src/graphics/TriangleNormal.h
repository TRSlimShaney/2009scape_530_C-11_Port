#ifndef RT4_TRIANGLENORMAL_H
#define RT4_TRIANGLENORMAL_H

#include "jvm/jvm.h"

namespace rt4 {

class TriangleNormal : public Object {
public:
    int z{};
    int x{};
    int y{};
};

} // namespace rt4

#endif
