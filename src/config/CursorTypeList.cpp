#include "config/CursorTypeList.h"

#include "cache/Js5.h"
#include "config/CursorType.h"
#include "core/Buffer.h"
#include "graphics/SoftwareSprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<CursorType>> CursorTypeList::types(64);
ObjectCache<Ref<SoftwareSprite>> CursorTypeList::sprites(2);
Ref<Js5> CursorTypeList::archive;
Ref<Js5> CursorTypeList::spritesArchive;

void CursorTypeList::init(Ref<Js5> cursorArchive, Ref<Js5> spriteArchive) {
    archive = cursorArchive;
    spritesArchive = spriteArchive;
}

Ref<CursorType> CursorTypeList::get(int id) {
    Ref<CursorType> type = types.get((int64_t)id);
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(33, id);
    type = jnew<CursorType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data), id);
    }
    types.put(type, (int64_t)id);
    return type;
}

void CursorTypeList::clear() {
    types.clear();
    sprites.clear();
}

void CursorTypeList::clean() {
    types.clean(5);
    sprites.clean(5);
}

void CursorTypeList::removeOld() {
    types.removeOld();
    sprites.removeOld();
}

} // namespace rt4
