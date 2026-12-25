#include "config/CursorTypeList.h"

#include "cache/Js5.h"
#include "config/CursorType.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftLruHashTable> CursorTypeList::types;
Ref<SoftLruHashTable> CursorTypeList::sprites;
Ref<Js5> CursorTypeList::archive;
Ref<Js5> CursorTypeList::spritesArchive;

void CursorTypeList::init(Ref<Js5> cursorArchive, Ref<Js5> spriteArchive) {
    archive = cursorArchive;
    spritesArchive = spriteArchive;
}

Ref<CursorType> CursorTypeList::get(int id) {
    Ref<CursorType> type = jcast<CursorType>(types->get((int64_t)id));
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(33, id);
    type = jnew<CursorType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data), id);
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

void CursorTypeList::clinit() {
    types = jnew<SoftLruHashTable>(64);
    sprites = jnew<SoftLruHashTable>(2);
}

} // namespace rt4
