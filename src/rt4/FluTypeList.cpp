// rt4/FluTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/FluTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/FluType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- FluTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> FluTypeList::types;
jvm::Ref<Js5> FluTypeList::archive;

FluTypeList::FluTypeList() {
}

FluTypeList::~FluTypeList() {
}

// client!qc.a (ZI)Lclient!ni;
jvm::Ref<FluType> FluTypeList::get(jint id) {
    jvm::Ref<FluType> floorUnderlay = jvm::jcast<FluType>(FluTypeList::types->get((jlong)id));
    if (floorUnderlay != nullptr) {
        return floorUnderlay;
    }
    jvm::JArray<jbyte> data = FluTypeList::archive->fetchFile(1, id);
    floorUnderlay = jvm::jnew<FluType>();
    if (data != nullptr) {
        floorUnderlay->decode(id, jvm::jnew<Buffer>(data));
    }
    FluTypeList::types->put(floorUnderlay, (jlong)id);
    return floorUnderlay;
}

// client!hc.a (Lclient!ve;I)V
void FluTypeList::init(jvm::Ref<Js5> fluArchive) {
    FluTypeList::archive = fluArchive;
}

// client!sd.f (B)V
void FluTypeList::removeSoft() {
    FluTypeList::types->removeSoft();
}

// client!ed.c (I)V
void FluTypeList::clear() {
    FluTypeList::types->clear();
}

// client!fk.b (IB)V
void FluTypeList::clean() {
    FluTypeList::types->clean(5);
}

// static initializers, in Java's textual order
void FluTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
