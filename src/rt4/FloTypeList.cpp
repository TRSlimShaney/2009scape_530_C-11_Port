// rt4/FloTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FloTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/FloType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FloTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> FloTypeList::types;
jint FloTypeList::capacity;
jvm::Ref<Js5> FloTypeList::archive;

FloTypeList::FloTypeList() {
}

FloTypeList::~FloTypeList() {
}

// client!qc.a (ZLclient!ve;)V
void FloTypeList::init(jvm::Ref<Js5> floArchive) {
    FloTypeList::archive = floArchive;
    FloTypeList::capacity = FloTypeList::archive->getGroupCapacity(4);
}

// client!um.a (BI)Lclient!wl;
jvm::Ref<FloType> FloTypeList::get(jint id) {
    jvm::Ref<FloType> floorOverlay = jvm::jcast<FloType>(FloTypeList::types->get((jlong)id));
    if (floorOverlay != nullptr) {
        return floorOverlay;
    }
    jvm::JArray<jbyte> data = FloTypeList::archive->fetchFile(4, id);
    floorOverlay = jvm::jnew<FloType>();
    if (data != nullptr) {
        floorOverlay->decode(jvm::jnew<Buffer>(data), id);
    }
    FloTypeList::types->put(floorOverlay, (jlong)id);
    return floorOverlay;
}

// client!uh.e (I)V
void FloTypeList::removeSoft() {
    FloTypeList::types->removeSoft();
}

// client!wh.a (I)V
void FloTypeList::clear() {
    FloTypeList::types->clear();
}

// client!aj.c (II)V
void FloTypeList::clean() {
    FloTypeList::types->clean(5);
}

// static initializers, in Java's textual order
void FloTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
