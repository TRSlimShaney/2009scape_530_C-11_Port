#include "rt4/IdkTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/IdkType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> IdkTypeList::types;
Ref<Js5> IdkTypeList::modelsArchive;
Ref<Js5> IdkTypeList::archive;
int IdkTypeList::count;

IdkTypeList::IdkTypeList() {
}

IdkTypeList::~IdkTypeList() {
}

void IdkTypeList::init(Ref<Js5> modelsJs5, Ref<Js5> idkJs5) {
    modelsArchive = modelsJs5;
    archive = idkJs5;
    IdkTypeList::count = archive->getGroupCapacity(3);
}

Ref<IdkType> IdkTypeList::get(int id) {
    Ref<IdkType> type = jcast<IdkType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> src = archive->fetchFile(3, id);
    type = jnew<IdkType>();
    if (src != nullptr) {
        type->decode(jnew<Buffer>(src));
    }
    types->put(type, (int64_t)id);
    return type;
}

void IdkTypeList::removeSoft() {
    types->removeSoft();
}

void IdkTypeList::clear() {
    types->clear();
}

void IdkTypeList::clean() {
    types->clean(5);
}

// static initializers, in Java's textual order
void IdkTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
