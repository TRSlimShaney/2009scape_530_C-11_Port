#include "config/VarpTypeList.h"

#include "cache/Js5.h"
#include "config/VarpType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> VarpTypeList::types;
Ref<Js5> VarpTypeList::archive;
int VarpTypeList::count;

void VarpTypeList::init(Ref<Js5> varpArchive) {
    archive = varpArchive;
    VarpTypeList::count = archive->getGroupCapacity(16);
}

Ref<VarpType> VarpTypeList::get(int id) {
    Ref<VarpType> varp = jcast<VarpType>(types->get((int64_t)id));
    if (varp != nullptr) {
        return varp;
    }
    JArray<int8_t> data = archive->fetchFile(16, id);
    varp = jnew<VarpType>();
    if (data != nullptr) {
        varp->decode(jnew<Buffer>(data));
    }
    types->put(varp, (int64_t)id);
    return varp;
}

void VarpTypeList::clear() {
    types->clear();
}

void VarpTypeList::removeSoft() {
    types->removeSoft();
}

void VarpTypeList::clean() {
    types->clean(5);
}

void VarpTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
