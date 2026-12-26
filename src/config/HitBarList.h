#ifndef RT4_HITBARLIST_H
#define RT4_HITBARLIST_H

#include "core/ObjectCache.h"
#include "graphics/Sprite.h"

namespace rt4 {

// The health some NPCs have over them, in place of the usual one. Without pictures, it is the usual one.
struct HitBar : Object {
    Ref<Sprite> empty, full;
};

class HitBarList {
public:
    static ObjectCache<Ref<HitBar>> hitBars;
};

} // namespace rt4

#endif
