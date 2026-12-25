#include "rt4/StructTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/StructType.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable> StructTypeList::types;
Ref<Js5> StructTypeList::archive;

StructTypeList::StructTypeList() {
}

StructTypeList::~StructTypeList() {
}

void StructTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

Ref<StructType> StructTypeList::get(int id) {
    Ref<StructType> type = jcast<StructType>(types->get((int64_t)id));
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

// static initializers, in Java's textual order
void StructTypeList::clinit() {
    types = jnew<LruHashTable>(64);
}

} // namespace rt4
