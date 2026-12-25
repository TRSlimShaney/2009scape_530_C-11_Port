#ifndef RT4_HITBARLIST_H
#define RT4_HITBARLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SoftLruHashTable;

class HitBarList {
public:
    static Ref<SoftLruHashTable> hitBars;

    static void clinit();
};

} // namespace rt4

#endif
