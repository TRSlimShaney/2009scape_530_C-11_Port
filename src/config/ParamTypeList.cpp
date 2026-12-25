#include "config/ParamTypeList.h"

#include "cache/Js5.h"
#include "config/ParamType.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<ParamType>> ParamTypeList::types;
Ref<Js5> ParamTypeList::archive;

void ParamTypeList::init(Ref<Js5> paramArchive) {
    archive = paramArchive;
}

Ref<ParamType> ParamTypeList::get(int id) {
    Ref<ParamType> paramType = types->get((int64_t)id);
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

void ParamTypeList::clinit() {
    types = jnew<LruHashTable<ParamType>>(64);
}

} // namespace rt4
