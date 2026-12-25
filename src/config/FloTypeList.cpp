#include "config/FloTypeList.h"

#include "cache/Js5.h"
#include "config/FloType.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<FloType>> FloTypeList::types(64);
int FloTypeList::capacity;
Ref<Js5> FloTypeList::archive;

void FloTypeList::init(Ref<Js5> floArchive) {
    archive = floArchive;
    capacity = archive->getGroupCapacity(4);
}

Ref<FloType> FloTypeList::get(int id) {
    Ref<FloType> floorOverlay = types.get((int64_t)id);
    if (floorOverlay != nullptr) {
        return floorOverlay;
    }
    JArray<int8_t> data = archive->fetchFile(4, id);
    floorOverlay = jnew<FloType>();
    if (data != nullptr) {
        floorOverlay->decode(jnew<Buffer>(data), id);
    }
    types.put(floorOverlay, (int64_t)id);
    return floorOverlay;
}

void FloTypeList::removeOld() {
    types.removeOld();
}

void FloTypeList::clear() {
    types.clear();
}

void FloTypeList::clean() {
    types.clean(5);
}

} // namespace rt4
