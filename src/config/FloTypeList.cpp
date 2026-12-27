#include "config/FloTypeList.h"

#include "config/ConfigList.inl"
#include "config/FloType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<FloTypeList, FloType>;

Ref<FloType> FloTypeList::create(int id) {
    const Ref<FloType> type = ConfigList::create(id);
    if (type->isWater) waterOverlayId = id;
    return type;
}

void FloTypeList::init(Js5& js5) {
    archive = js5;
    capacity = archive->getGroupCapacity(GROUP);
}

} // namespace rt4
