#ifndef RT4_EQUIPMENT_H
#define RT4_EQUIPMENT_H

#include "jvm/jvm.h"

namespace rt4 {

class Equipment {
public:
    static JArray<int> objIds;

    static void init();
};

} // namespace rt4

#endif
