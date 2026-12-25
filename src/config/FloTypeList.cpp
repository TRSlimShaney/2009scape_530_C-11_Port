#include "config/FloTypeList.h"

#include "cache/Js5.h"
#include "config/FloType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> FloTypeList::types;
int FloTypeList::capacity;
Ref<Js5> FloTypeList::archive;

void FloTypeList::init(Ref<Js5> floArchive) {
    archive = floArchive;
    capacity = archive->getGroupCapacity(4);
}

Ref<FloType> FloTypeList::get(int id) {
    Ref<FloType> floorOverlay = jcast<FloType>(types->get((int64_t)id));
    if (floorOverlay != nullptr) {
        return floorOverlay;
    }
    JArray<int8_t> data = archive->fetchFile(4, id);
    floorOverlay = jnew<FloType>();
    if (data != nullptr) {
        floorOverlay->decode(jnew<Buffer>(data), id);
    }
    types->put(floorOverlay, (int64_t)id);
    return floorOverlay;
}

void FloTypeList::removeSoft() {
    types->removeSoft();
}

void FloTypeList::clear() {
    types->clear();
}

void FloTypeList::clean() {
    types->clean(5);
}

void FloTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
