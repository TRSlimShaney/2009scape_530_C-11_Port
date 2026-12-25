#include "rt4/InvTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/InvType.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable> InvTypeList::types;
Ref<Js5> InvTypeList::archive;

InvTypeList::InvTypeList() {
}

InvTypeList::~InvTypeList() {
}

void InvTypeList::init(Ref<Js5> invArchive) {
    archive = invArchive;
}

Ref<InvType> InvTypeList::get(int id) {
    Ref<InvType> invType = jcast<InvType>(types->get((int64_t)id));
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

// static initializers, in Java's textual order
void InvTypeList::clinit() {
    types = jnew<LruHashTable>(64);
}

} // namespace rt4
