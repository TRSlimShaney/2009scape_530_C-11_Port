#include "config/InvTypeList.h"

#include "cache/Js5.h"
#include "config/InvType.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<InvType>> InvTypeList::types;
Ref<Js5> InvTypeList::archive;

void InvTypeList::init(Ref<Js5> invArchive) {
    archive = invArchive;
}

Ref<InvType> InvTypeList::get(int id) {
    Ref<InvType> invType = types->get((int64_t)id);
    if (invType != nullptr) {
        return invType;
    }
    JArray<int8_t> data = archive->fetchFile(5, id);
    invType = jnew<InvType>();
    if (data != nullptr) {
        invType->decode(jnew<Buffer>(data));
    }
    types->put(invType, (int64_t)id);
    return invType;
}

void InvTypeList::clinit() {
    types = jnew<LruHashTable<InvType>>(64);
}

} // namespace rt4
