// rt4/ParamTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/ParamTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/ParamType.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- ParamTypeList ---------------------------------------------------------

jvm::Ref<LruHashTable> ParamTypeList::types;
jvm::Ref<Js5> ParamTypeList::archive;

ParamTypeList::ParamTypeList() {
}

ParamTypeList::~ParamTypeList() {
}

// client!sf.a (BLclient!ve;)V
void ParamTypeList::init(jvm::Ref<Js5> paramArchive) {
    ParamTypeList::archive = paramArchive;
}

// client!ih.a (II)Lclient!hn;
jvm::Ref<ParamType> ParamTypeList::get(jint id) {
    jvm::Ref<ParamType> paramType = jvm::jcast<ParamType>(ParamTypeList::types->get((jlong)id));
    if (paramType != nullptr) {
        return paramType;
    }
    jvm::JArray<jbyte> data = ParamTypeList::archive->fetchFile(11, id);
    paramType = jvm::jnew<ParamType>();
    if (data != nullptr) {
        paramType->decode(jvm::jnew<Buffer>(data));
    }
    ParamTypeList::types->put(paramType, (jlong)id);
    return paramType;
}

// static initializers, in Java's textual order
void ParamTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}


} // namespace rt4
