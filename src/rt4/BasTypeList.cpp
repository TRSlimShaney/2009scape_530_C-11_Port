// rt4/BasTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/BasTypeList.h"

#include "rt4/BasType.h"
#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BasTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> BasTypeList::types;
jvm::Ref<Js5> BasTypeList::archive;

BasTypeList::BasTypeList() {
}

BasTypeList::~BasTypeList() {
}

// client!ge.a (BLclient!ve;)V
void BasTypeList::init(jvm::Ref<Js5> js5) {
    BasTypeList::archive = js5;
}

// client!hb.a (ZI)Lclient!ck;
jvm::Ref<BasType> BasTypeList::get(jint id) {
    jvm::Ref<BasType> type = jvm::jcast<BasType>(BasTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> data = BasTypeList::archive->fetchFile(32, id);
    type = jvm::jnew<BasType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data));
    }
    type->postDecode();
    BasTypeList::types->put(type, (jlong)id);
    return type;
}

// client!jk.e (B)V
void BasTypeList::clear() {
    BasTypeList::types->clear();
}

// client!bi.c (II)V
void BasTypeList::clean() {
    BasTypeList::types->clean(5);
}

// client!di.d (I)V
void BasTypeList::removeSoft() {
    BasTypeList::types->removeSoft();
}

// static initializers, in Java's textual order
void BasTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
