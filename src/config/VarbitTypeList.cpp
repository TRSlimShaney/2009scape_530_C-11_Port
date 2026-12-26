#include "config/VarbitTypeList.h"

#include "config/ConfigList.inl"
#include "config/VarbitType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<VarbitTypeList, VarbitType>;

void VarbitTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

} // namespace rt4
