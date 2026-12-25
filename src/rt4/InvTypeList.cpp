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

jvm::Ref<LruHashTable> InvTypeList::types;
jvm::Ref<Js5> InvTypeList::archive;

InvTypeList::InvTypeList() {
}

InvTypeList::~InvTypeList() {
}

void InvTypeList::init(jvm::Ref<Js5> invArchive) {
    archive = invArchive;
}

jvm::Ref<InvType> InvTypeList::get(int id) {
    jvm::Ref<InvType> invType = jvm::jcast<InvType>(types->get((int64_t)id));
    if (invType != nullptr) {
        return invType;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(5, id);
    invType = jvm::jnew<InvType>();
    if (data != nullptr) {
        invType->decode(jvm::jnew<Buffer>(data));
    }
    types->put(invType, (int64_t)id);
    return invType;
}

// static initializers, in Java's textual order
void InvTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(64);
}

} // namespace rt4
