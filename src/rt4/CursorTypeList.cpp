#include "rt4/CursorTypeList.h"

#include "rt4/Buffer.h"
#include "rt4/CursorType.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<SoftLruHashTable> CursorTypeList::types;
jvm::Ref<SoftLruHashTable> CursorTypeList::sprites;
jvm::Ref<Js5> CursorTypeList::archive;
jvm::Ref<Js5> CursorTypeList::spritesArchive;

CursorTypeList::CursorTypeList() {
}

CursorTypeList::~CursorTypeList() {
}

void CursorTypeList::init(jvm::Ref<Js5> cursorArchive, jvm::Ref<Js5> spriteArchive) {
    archive = cursorArchive;
    spritesArchive = spriteArchive;
}

jvm::Ref<CursorType> CursorTypeList::get(int id) {
    jvm::Ref<CursorType> type = jvm::jcast<CursorType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    jvm::JArray<int8_t> data = archive->fetchFile(33, id);
    type = jvm::jnew<CursorType>();
    if (data != nullptr) {
        type->decode(jvm::jnew<Buffer>(data), id);
    }
    types->put(type, (int64_t)id);
    return type;
}

void CursorTypeList::clear() {
    types->clear();
    sprites->clear();
}

void CursorTypeList::clean() {
    types->clean(5);
    sprites->clean(5);
}

void CursorTypeList::removeSoft() {
    types->removeSoft();
    sprites->removeSoft();
}

// static initializers, in Java's textual order
void CursorTypeList::clinit() {
    types = jvm::jnew<SoftLruHashTable>(64);
    sprites = jvm::jnew<SoftLruHashTable>(2);
}

} // namespace rt4
