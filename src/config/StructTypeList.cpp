#include "config/StructTypeList.h"

#include "cache/Js5.h"
#include "config/StructType.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<StructType>> StructTypeList::types;
Ref<Js5> StructTypeList::archive;

void StructTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

Ref<StructType> StructTypeList::get(int id) {
    Ref<StructType> type = types->get((int64_t)id);
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(26, id);
    type = jnew<StructType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data));
    }
    types->put(type, (int64_t)id);
    return type;
}

void StructTypeList::clinit() {
    types = jnew<LruHashTable<StructType>>(64);
}

} // namespace rt4
