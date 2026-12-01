// rt4/StructTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/StructTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/StructType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- StructTypeList --------------------------------------------------------

jvm::Ref<LruHashTable> StructTypeList::types;
jvm::Ref<Js5> StructTypeList::archive;

StructTypeList::StructTypeList() {
}

StructTypeList::~StructTypeList() {
}

// client!eh.a (Lclient!ve;I)V
void StructTypeList::init(jvm::Ref<Js5> js5) {
    StructTypeList::archive = js5;
}

// client!jj.a (BI)Lclient!lk;
jvm::Ref<StructType> StructTypeList::get(jint id) {
    jvm::Ref<StructType> type = jvm::jcast<StructType>(StructTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> data = StructTypeList::archive->fetchFile(26, id);
    type = jvm::jnew<StructType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data));
    }
    StructTypeList::types->put(type, (jlong)id);
    return type;
}

// static initializers, in Java's textual order
void StructTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}


} // namespace rt4
