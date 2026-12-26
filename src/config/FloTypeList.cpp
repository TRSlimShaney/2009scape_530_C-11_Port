#include "config/FloTypeList.h"

#include "config/ConfigList.inl"
#include "config/FloType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<FloTypeList, FloType>;

int FloTypeList::capacity;

void FloTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
    capacity = archive->getGroupCapacity(GROUP);
}

} // namespace rt4
