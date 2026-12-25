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

jvm::Ref<LruHashTable> ParamTypeList::types;
jvm::Ref<Js5> ParamTypeList::archive;

ParamTypeList::ParamTypeList() {
}

ParamTypeList::~ParamTypeList() {
}

void ParamTypeList::init(jvm::Ref<Js5> paramArchive) {
    archive = paramArchive;
}

jvm::Ref<ParamType> ParamTypeList::get(int id) {
    jvm::Ref<ParamType> paramType = jvm::jcast<ParamType>(types->get((int64_t)id));
    if (paramType != nullptr) {
        return paramType;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(11, id);
    paramType = jvm::jnew<ParamType>();
    if (data != nullptr) {
        paramType->decode(jvm::jnew<Buffer>(data));
    }
    types->put(paramType, (int64_t)id);
    return paramType;
}

// static initializers, in Java's textual order
void ParamTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}

} // namespace rt4
