#include "config/FluTypeList.h"

#include "cache/Js5.h"
#include "config/FluType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> FluTypeList::types;
Ref<Js5> FluTypeList::archive;

Ref<FluType> FluTypeList::get(int id) {
    Ref<FluType> floorUnderlay = jcast<FluType>(types->get((int64_t)id));
    if (floorUnderlay != nullptr) {
        return floorUnderlay;
    }
    JArray<int8_t> data = archive->fetchFile(1, id);
    floorUnderlay = jnew<FluType>();
    if (data != nullptr) {
        floorUnderlay->decode(id, jnew<Buffer>(data));
    }
    types->put(floorUnderlay, (int64_t)id);
    return floorUnderlay;
}

void FluTypeList::init(Ref<Js5> fluArchive) {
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

void FluTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
