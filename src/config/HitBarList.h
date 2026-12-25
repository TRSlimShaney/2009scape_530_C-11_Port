#ifndef RT4_HITBARLIST_H
#define RT4_HITBARLIST_H

#include "jvm/jvm.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Sprite;

class HitBarList {
public:
    static ObjectCache<JArray<Ref<Sprite>>> hitBars;
};

} // namespace rt4

#endif
