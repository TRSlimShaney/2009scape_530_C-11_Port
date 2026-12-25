#include "rt4/VarpTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/VarpType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> VarpTypeList::types;
Ref<Js5> VarpTypeList::archive;
int VarpTypeList::count;

VarpTypeList::VarpTypeList() {
}

VarpTypeList::~VarpTypeList() {
}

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

// static initializers, in Java's textual order
void VarpTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
