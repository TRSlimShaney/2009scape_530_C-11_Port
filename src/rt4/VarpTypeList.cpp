// rt4/VarpTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- VarpTypeList ----------------------------------------------------------

jvm::Ref<SoftLruHashTable> VarpTypeList::types;
jvm::Ref<Js5> VarpTypeList::archive;
jint VarpTypeList::count;

VarpTypeList::VarpTypeList() {
}

VarpTypeList::~VarpTypeList() {
}

// client!sj.a (Lclient!ve;B)V
void VarpTypeList::init(jvm::Ref<Js5> varpArchive) {
    VarpTypeList::archive = varpArchive;
    VarpTypeList::count = VarpTypeList::archive->getGroupCapacity(16);
}

// client!ub.a (II)Lclient!eh;
jvm::Ref<VarpType> VarpTypeList::get(jint id) {
    jvm::Ref<VarpType> varp = jvm::jcast<VarpType>(VarpTypeList::types->get((jlong)id));
    if (varp != nullptr) {
        return varp;
    }
    jvm::JArray<jbyte> data = VarpTypeList::archive->fetchFile(16, id);
    varp = jvm::jnew<VarpType>();
    if (data != nullptr) {
        varp->decode(jvm::jnew<Buffer>(data));
    }
    VarpTypeList::types->put(varp, (jlong)id);
    return varp;
}

// client!ud.d (I)V
void VarpTypeList::clear() {
    VarpTypeList::types->clear();
}

// client!ab.b (B)V
void VarpTypeList::removeSoft() {
    VarpTypeList::types->removeSoft();
}

// client!bn.c (II)V
void VarpTypeList::clean() {
    VarpTypeList::types->clean(5);
}

// static initializers, in Java's textual order
void VarpTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
