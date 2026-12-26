#include "config/HitBarList.h"

#include "graphics/Sprite.h"
#include "jvm/jvm.h"

namespace rt4 {

ObjectCache<Array<Ref<Sprite>>> HitBarList::hitBars(4);

} // namespace rt4
