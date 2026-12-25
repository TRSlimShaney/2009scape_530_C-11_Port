#ifndef RT4_HITBARLIST_H
#define RT4_HITBARLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class SoftLruHashTable;

class HitBarList : public jvm::JObject {
public:
    static jvm::Ref<SoftLruHashTable> hitBars;

    HitBarList();
    virtual ~HitBarList();

    static void clinit();
};

} // namespace rt4

#endif
