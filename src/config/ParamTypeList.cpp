#include "config/ParamTypeList.h"

#include "config/ConfigList.inl"
#include "config/ParamType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<ParamTypeList, ParamType>;

void ParamTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

} // namespace rt4
