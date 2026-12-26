#include "config/StructTypeList.h"

#include "config/ConfigList.inl"
#include "config/StructType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<StructTypeList, StructType>;

void StructTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

} // namespace rt4
