#ifndef RT4_HITBARLIST_H
#define RT4_HITBARLIST_H

#include "core/Array.h"
#include "core/ObjectCache.h"

namespace rt4 {

class Sprite;

class HitBarList {
public:
    static ObjectCache<Array<Ref<Sprite>>> hitBars;
};

} // namespace rt4

#endif
