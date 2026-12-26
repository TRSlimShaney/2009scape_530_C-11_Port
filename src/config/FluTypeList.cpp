#include "config/FluTypeList.h"

#include "config/ConfigList.inl"
#include "config/FluType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<FluTypeList, FluType>;

void FluTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

} // namespace rt4
