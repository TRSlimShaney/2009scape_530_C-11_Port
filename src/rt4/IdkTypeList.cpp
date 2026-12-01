// rt4/IdkTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/IdkTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/IdkType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- IdkTypeList -----------------------------------------------------------

jvm::Ref<SoftLruHashTable> IdkTypeList::types;
jvm::Ref<Js5> IdkTypeList::modelsArchive;
jvm::Ref<Js5> IdkTypeList::archive;
jint IdkTypeList::count;

IdkTypeList::IdkTypeList() {
}

IdkTypeList::~IdkTypeList() {
}

// client!jl.a (ILclient!ve;Lclient!ve;)V
void IdkTypeList::init(jvm::Ref<Js5> modelsJs5, jvm::Ref<Js5> idkJs5) {
    IdkTypeList::modelsArchive = modelsJs5;
    IdkTypeList::archive = idkJs5;
    IdkTypeList::count = IdkTypeList::archive->getGroupCapacity(3);
}

// client!gg.d (II)Lclient!dm;
jvm::Ref<IdkType> IdkTypeList::get(jint id) {
    jvm::Ref<IdkType> type = jvm::jcast<IdkType>(IdkTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> src = IdkTypeList::archive->fetchFile(3, id);
    type = jvm::jnew<IdkType>();
    if (src != nullptr) {
        type->decode(jvm::jnew<Buffer>(src));
    }
    IdkTypeList::types->put(type, (jlong)id);
    return type;
}

// client!oi.a (I)V
void IdkTypeList::removeSoft() {
    IdkTypeList::types->removeSoft();
}

// client!t.b (I)V
void IdkTypeList::clear() {
    IdkTypeList::types->clear();
}

// client!te.a (IZ)V
void IdkTypeList::clean() {
    IdkTypeList::types->clean(5);
}

// static initializers, in Java's textual order
void IdkTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
