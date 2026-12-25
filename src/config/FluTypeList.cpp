#include "config/FluTypeList.h"

#include "cache/Js5.h"
#include "config/FluType.h"
#include "core/Buffer.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<FluType>> FluTypeList::types(64);
Ref<Js5> FluTypeList::archive;

Ref<FluType> FluTypeList::get(int id) {
    Ref<FluType> floorUnderlay = types.get((int64_t)id);
    if (floorUnderlay != nullptr) {
        return floorUnderlay;
    }
    JArray<int8_t> data = archive->fetchFile(1, id);
    floorUnderlay = jnew<FluType>();
    if (data != nullptr) {
        floorUnderlay->decode(id, jnew<Buffer>(data));
    }
    types.put(floorUnderlay, (int64_t)id);
    return floorUnderlay;
}

void FluTypeList::init(Ref<Js5> fluArchive) {
    archive = fluArchive;
}

void FluTypeList::removeOld() {
    types.removeOld();
}

void FluTypeList::clear() {
    types.clear();
}

void FluTypeList::clean() {
    types.clean(5);
}

} // namespace rt4
