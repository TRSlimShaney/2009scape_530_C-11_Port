#include "config/InvTypeList.h"

#include "config/ConfigList.inl"
#include "config/InvType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<InvTypeList, InvType>;

void InvTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

} // namespace rt4
