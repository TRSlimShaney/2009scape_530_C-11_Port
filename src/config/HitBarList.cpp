#include "config/HitBarList.h"

#include "core/Array.h"
#include "graphics/Sprite.h"

namespace rt4 {

ObjectCache<Array<Ref<Sprite>>> HitBarList::hitBars(4);

} // namespace rt4
