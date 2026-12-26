#include "config/IdkTypeList.h"

#include "config/ConfigList.inl"
#include "config/IdkType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<IdkTypeList, IdkType>;

Ref<Js5> IdkTypeList::modelsArchive;
int IdkTypeList::count;

void IdkTypeList::init(const Ref<Js5>& modelsJs5, const Ref<Js5>& idkJs5) {
    modelsArchive = modelsJs5;
    archive = idkJs5;
    count = archive->getGroupCapacity(GROUP);
}

} // namespace rt4
