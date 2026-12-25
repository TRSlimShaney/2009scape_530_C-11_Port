#include "config/EnumTypeList.h"

#include "cache/Js5.h"
#include "config/EnumType.h"
#include "core/Buffer.h"
#include "core/LruHashTable.h"
#include "core/SecondaryNode.h"
#include "ui/SmaaMenu.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<LruHashTable<EnumType>> EnumTypeList::types;
Ref<Js5> EnumTypeList::archive;

void EnumTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

Ref<EnumType> EnumTypeList::get(int id) {
    Ref<EnumType> type = types->get((int64_t)id);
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

void EnumTypeList::clinit() {
    types = jnew<LruHashTable<EnumType>>(128);
}

} // namespace rt4
