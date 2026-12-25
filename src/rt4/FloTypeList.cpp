#include "rt4/FloTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/FloType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> FloTypeList::types;
int FloTypeList::capacity;
Ref<Js5> FloTypeList::archive;

FloTypeList::FloTypeList() {
}

FloTypeList::~FloTypeList() {
}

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

// static initializers, in Java's textual order
void FloTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
