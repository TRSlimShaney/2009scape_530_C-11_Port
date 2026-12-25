#include "rt4/ParamTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/ParamType.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable> ParamTypeList::types;
Ref<Js5> ParamTypeList::archive;

ParamTypeList::ParamTypeList() {
}

ParamTypeList::~ParamTypeList() {
}

void ParamTypeList::init(Ref<Js5> paramArchive) {
    archive = paramArchive;
}

Ref<ParamType> ParamTypeList::get(int id) {
    Ref<ParamType> paramType = jcast<ParamType>(types->get((int64_t)id));
    if (paramType != nullptr) {
        return paramType;
    }
    JArray<int8_t> data = archive->fetchFile(11, id);
    paramType = jnew<ParamType>();
    if (data != nullptr) {
        paramType->decode(jnew<Buffer>(data));
    }
    types->put(paramType, (int64_t)id);
    return paramType;
}

// static initializers, in Java's textual order
void ParamTypeList::clinit() {
    types = jnew<LruHashTable>(64);
}

} // namespace rt4
