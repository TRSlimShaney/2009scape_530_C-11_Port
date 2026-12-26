#include "config/IdkTypeList.h"

#include "config/ConfigList.inl"
#include "config/IdkType.h"
#include "core/Object.h"

namespace rt4 {

template class ConfigList<IdkTypeList, IdkType>;

Borrowed<Js5> IdkTypeList::modelsArchive;
int IdkTypeList::count;

void IdkTypeList::init(Js5& modelsJs5, Js5& idkJs5) {
    modelsArchive = modelsJs5;
    archive = idkJs5;
    count = archive->getGroupCapacity(GROUP);
}

} // namespace rt4
