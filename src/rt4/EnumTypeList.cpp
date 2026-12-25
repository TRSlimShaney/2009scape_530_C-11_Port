#include "rt4/EnumTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/EnumType.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/SmaaMenu.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<LruHashTable> EnumTypeList::types;
jvm::Ref<Js5> EnumTypeList::archive;

EnumTypeList::EnumTypeList() {
}

EnumTypeList::~EnumTypeList() {
}

void EnumTypeList::init(jvm::Ref<Js5> js5) {
    archive = js5;
}

jvm::Ref<EnumType> EnumTypeList::get(int id) {
    jvm::Ref<EnumType> type = jvm::jcast<EnumType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    type = SmaaMenu::names(id);  // not in Java
    if (type != nullptr) {
        types->put(type, (int64_t)id);
        return type;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    type = jvm::jnew<EnumType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data));
    }
    types->put(type, (int64_t)id);
    return type;
}

int EnumTypeList::getFileId(int id) {
    return id & 0xFF;
}

int EnumTypeList::getGroupId(int id) {
    return jvm::iushr(id, 8);
}

// static initializers, in Java's textual order
void EnumTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(128);
}

} // namespace rt4
