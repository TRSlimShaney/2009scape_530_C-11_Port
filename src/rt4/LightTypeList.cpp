// rt4/LightTypeList.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/LightTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LightType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- LightTypeList ---------------------------------------------------------

jvm::Ref<SoftLruHashTable> LightTypeList::types;
jvm::Ref<Js5> LightTypeList::archive;

LightTypeList::LightTypeList() {
}

LightTypeList::~LightTypeList() {
}

// client!id.a (Lclient!ve;B)V
void LightTypeList::init(jvm::Ref<Js5> js5) {
    LightTypeList::archive = js5;
}

// client!la.a (II)Lclient!ic;
jvm::Ref<LightType> LightTypeList::get(jint id) {
    jvm::Ref<LightType> type = jvm::jcast<LightType>(LightTypeList::types->get((jlong)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<jbyte> data = LightTypeList::archive->fetchFile(31, id);
    type = jvm::jnew<LightType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    LightTypeList::types->put(type, (jlong)id);
    return type;
}

// client!c.c (II)V
void LightTypeList::clean() {
    LightTypeList::types->clean(5);
}

// client!gd.b (I)V
void LightTypeList::clear() {
    LightTypeList::types->clear();
}

// client!hd.a (I)V
void LightTypeList::removeSoft() {
    LightTypeList::types->removeSoft();
}

// static initializers, in Java's textual order
void LightTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}


} // namespace rt4
