#include "config/VarpTypeList.h"

#include "config/ConfigList.inl"
#include "config/VarpType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<VarpTypeList, VarpType>;

int VarpTypeList::count;

void VarpTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
    count = archive->getGroupCapacity(GROUP);
}

} // namespace rt4
