#include "config/LightTypeList.h"

#include "config/ConfigList.inl"
#include "config/LightType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<LightTypeList, LightType>;

void LightTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

} // namespace rt4
