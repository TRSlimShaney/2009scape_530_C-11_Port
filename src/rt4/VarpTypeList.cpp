#include "rt4/VarpTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/VarpType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftLruHashTable> VarpTypeList::types;
jvm::Ref<Js5> VarpTypeList::archive;
int VarpTypeList::count;

VarpTypeList::VarpTypeList() {
}

VarpTypeList::~VarpTypeList() {
}

void VarpTypeList::init(jvm::Ref<Js5> varpArchive) {
    archive = varpArchive;
    VarpTypeList::count = archive->getGroupCapacity(16);
}

jvm::Ref<VarpType> VarpTypeList::get(int id) {
    jvm::Ref<VarpType> varp = jvm::jcast<VarpType>(types->get((int64_t)id));
    if (varp != nullptr) {
        return varp;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(16, id);
    varp = jvm::jnew<VarpType>();
    if (data != nullptr) {
        varp->decode(jvm::jnew<Buffer>(data));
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
    types = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
