#include "rt4/FluTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/FluType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftLruHashTable> FluTypeList::types;
jvm::Ref<Js5> FluTypeList::archive;

FluTypeList::FluTypeList() {
}

FluTypeList::~FluTypeList() {
}

jvm::Ref<FluType> FluTypeList::get(int id) {
    jvm::Ref<FluType> floorUnderlay = jvm::jcast<FluType>(types->get((int64_t)id));
    if (floorUnderlay != nullptr) {
        return floorUnderlay;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(1, id);
    floorUnderlay = jvm::jnew<FluType>();
    if (data != nullptr) {
        floorUnderlay->decode(id, jvm::jnew<Buffer>(data));
    }
    types->put(floorUnderlay, (int64_t)id);
    return floorUnderlay;
}

void FluTypeList::init(jvm::Ref<Js5> fluArchive) {
    archive = fluArchive;
}

void FluTypeList::removeSoft() {
    types->removeSoft();
}

void FluTypeList::clear() {
    types->clear();
}

void FluTypeList::clean() {
    types->clean(5);
}

// static initializers, in Java's textual order
void FluTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
