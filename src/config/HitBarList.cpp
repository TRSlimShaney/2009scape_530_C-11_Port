#include "config/HitBarList.h"

#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> HitBarList::hitBars;

void HitBarList::clinit() {
    hitBars = jnew<SoftLruHashTable>(4);
}

} // namespace rt4
