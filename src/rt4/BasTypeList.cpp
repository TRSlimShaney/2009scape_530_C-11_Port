#include "rt4/BasTypeList.h"

#include "rt4/BasType.h"
#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftLruHashTable> BasTypeList::types;
jvm::Ref<Js5> BasTypeList::archive;

BasTypeList::BasTypeList() {
}

BasTypeList::~BasTypeList() {
}

void BasTypeList::init(jvm::Ref<Js5> js5) {
    archive = js5;
}

jvm::Ref<BasType> BasTypeList::get(int id) {
    jvm::Ref<BasType> type = jvm::jcast<BasType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(32, id);
    type = jvm::jnew<BasType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data));
    }
    type->postDecode();
    types->put(type, (int64_t)id);
    return type;
}

void BasTypeList::clear() {
    types->clear();
}

void BasTypeList::clean() {
    types->clean(5);
}

void BasTypeList::removeSoft() {
    types->removeSoft();
}

// static initializers, in Java's textual order
void BasTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
