#include "config/BasTypeList.h"

#include "config/BasType.h"
#include "config/ConfigList.inl"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<BasTypeList, BasType>;

BasTypeList::BasTypeList() : standard(makeRef<BasType>()) {}

void BasTypeList::init(Js5& js5) {
    archive = js5;
}

} // namespace rt4
