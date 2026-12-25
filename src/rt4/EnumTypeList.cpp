// rt4/EnumTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- EnumTypeList ----------------------------------------------------------

jvm::Ref<LruHashTable> EnumTypeList::types;
jvm::Ref<Js5> EnumTypeList::archive;

EnumTypeList::EnumTypeList() {
}

EnumTypeList::~EnumTypeList() {
}

// client!gl.a (Lclient!ve;I)V
void EnumTypeList::init(jvm::Ref<Js5> js5) {
    EnumTypeList::archive = js5;
}

// client!ui.a (IZ)Lclient!ml;
jvm::Ref<EnumType> EnumTypeList::get(jint id) {
    jvm::Ref<EnumType> type = jvm::jcast<EnumType>(EnumTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    type = SmaaMenu::names(id);  // not in Java
    if (type != nullptr) {
        EnumTypeList::types->put(type, (jlong)id);
        return type;
    }
    jvm::JArray<jbyte> data = EnumTypeList::archive->fetchFile(EnumTypeList::getGroupId(id), EnumTypeList::getFileId(id));
    type = jvm::jnew<EnumType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data));
    }
    EnumTypeList::types->put(type, (jlong)id);
    return type;
}

// client!i.e (BI)I
jint EnumTypeList::getFileId(jint id) {
    return id & 0xFF;
}

// client!hi.a (BI)I
jint EnumTypeList::getGroupId(jint id) {
    return jvm::iushr(id, 8);
}

// static initializers, in Java's textual order
void EnumTypeList::clinit() {
    types = jvm::jnew<LruHashTable>(128);
}


} // namespace rt4
