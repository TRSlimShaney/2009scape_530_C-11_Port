#include "config/EnumTypeList.h"

#include "config/ConfigList.inl"
#include "config/EnumType.h"
#include "core/Object.h"
#include "ui/SmaaMenu.h"

namespace rt4 {

template class ConfigList<EnumTypeList, EnumType>;

void EnumTypeList::init(const Ref<Js5>& js5) {
    archive = js5;
}

Ref<EnumType> EnumTypeList::create(int id) {
    const Ref<EnumType> ours = SmaaMenu::names(id);  // not in the archive: made for this client's menu
    return ours != nullptr ? ours : ConfigList::create(id);
}

} // namespace rt4
