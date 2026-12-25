#include "config/BasTypeList.h"

#include "config/BasType.h"
#include "config/ConfigList.inl"

namespace rt4 {

template class ConfigList<BasTypeList, BasType>;

void BasTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

} // namespace rt4
