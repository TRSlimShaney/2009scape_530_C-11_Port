#include "rt4/LightTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/Js5.h"
#include "rt4/LightType.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> LightTypeList::types;
Ref<Js5> LightTypeList::archive;

LightTypeList::LightTypeList() {
}

LightTypeList::~LightTypeList() {
}

void LightTypeList::init(Ref<Js5> js5) {
    archive = js5;
}

Ref<LightType> LightTypeList::get(int id) {
    Ref<LightType> type = jcast<LightType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(31, id);
    type = jnew<LightType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data), id);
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
    types = jnew<SoftLruHashTable>(64);
}

} // namespace rt4
