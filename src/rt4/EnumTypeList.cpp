#include "rt4/EnumTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/EnumType.h"
#include "rt4/Js5.h"
#include "rt4/LruHashTable.h"
#include "rt4/SecondaryNode.h"
#include "rt4/SmaaMenu.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable> EnumTypeList::types;
Ref<Js5> EnumTypeList::archive;

EnumTypeList::EnumTypeList() {
}

EnumTypeList::~EnumTypeList() {
}

void EnumTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

Ref<EnumType> EnumTypeList::get(int id) {
    Ref<EnumType> type = jcast<EnumType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    type = SmaaMenu::names(id);  // not in Java
    if (type != nullptr) {
        types->put(type, (int64_t)id);
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(getGroupId(id), getFileId(id));
    type = jnew<EnumType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data));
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
    types = jnew<LruHashTable>(128);
}

} // namespace rt4
