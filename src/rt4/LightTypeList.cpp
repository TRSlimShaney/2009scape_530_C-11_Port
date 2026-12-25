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

jvm::Ref<SoftLruHashTable> LightTypeList::types;
jvm::Ref<Js5> LightTypeList::archive;

LightTypeList::LightTypeList() {
}

LightTypeList::~LightTypeList() {
}

void LightTypeList::init(jvm::Ref<Js5> js5) {
    archive = js5;
}

jvm::Ref<LightType> LightTypeList::get(int id) {
    jvm::Ref<LightType> type = jvm::jcast<LightType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(31, id);
    type = jvm::jnew<LightType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    types->put(type, (int64_t)id);
    return type;
}

void LightTypeList::clean() {
    types->clean(5);
}

void LightTypeList::clear() {
    types->clear();
}

void LightTypeList::removeSoft() {
    types->removeSoft();
}

// static initializers, in Java's textual order
void LightTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
}

} // namespace rt4
