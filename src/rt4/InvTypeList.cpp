// rt4/InvTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/InvTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/InvType.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- InvTypeList -----------------------------------------------------------

jvm::Ref<LruHashTable> InvTypeList::types;
jvm::Ref<Js5> InvTypeList::archive;

InvTypeList::InvTypeList() {
}

InvTypeList::~InvTypeList() {
}

// client!je.a (ILclient!ve;)V
void InvTypeList::init(jvm::Ref<Js5> invArchive) {
    InvTypeList::archive = invArchive;
}

// client!u.a (II)Lclient!md;
jvm::Ref<InvType> InvTypeList::get(jint id) {
    jvm::Ref<InvType> invType = jvm::jcast<InvType>(InvTypeList::types->get((jlong)id));
    if (invType != nullptr) {
        return invType;
    }
    jvm::JArray<jbyte> data = InvTypeList::archive->fetchFile(5, id);
    invType = jvm::jnew<InvType>();
    if (data != nullptr) {
        invType->decode(jvm::jnew<Buffer>(data));
    }
    InvTypeList::types->put(invType, (jlong)id);
    return invType;
}

// static initializers, in Java's textual order
void InvTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}


} // namespace rt4
