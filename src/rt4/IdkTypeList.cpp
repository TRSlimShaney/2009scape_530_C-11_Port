#include "rt4/IdkTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/IdkType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftLruHashTable> IdkTypeList::types;
jvm::Ref<Js5> IdkTypeList::modelsArchive;
jvm::Ref<Js5> IdkTypeList::archive;
int IdkTypeList::count;

IdkTypeList::IdkTypeList() {
}

IdkTypeList::~IdkTypeList() {
}

void IdkTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> idkJs5) {
    modelsArchive = modelsJs5;
    archive = idkJs5;
    IdkTypeList::count = archive->getGroupCapacity(3);
}

jvm::Ref<IdkType> IdkTypeList::get(int id) {
    jvm::Ref<IdkType> type = jvm::jcast<IdkType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<int8_t> src = archive->fetchFile(3, id);
    type = jvm::jnew<IdkType>();
    if (src != nullptr) {
        type->decode(jvm::jnew<Buffer>(src));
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
    types = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
