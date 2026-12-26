#include "config/CursorTypeList.h"

#include "config/ConfigList.inl"
#include "config/CursorType.h"
#include "core/Object.h"
#include "graphics/SoftwareSprite.h"

namespace rt4 {

template class ConfigList<CursorTypeList, CursorType>;

ObjectCache<Ref<SoftwareSprite>> CursorTypeList::sprites(2);
Ref<Js5> CursorTypeList::spritesArchive;

void CursorTypeList::init(const Ref<Js5>& cursorArchive, const Ref<Js5>& spriteArchive) {
    archive = cursorArchive;
    spritesArchive = spriteArchive;
}

void CursorTypeList::clear() {
    ConfigList::clear();
    sprites.clear();
}

void CursorTypeList::clean() {
    ConfigList::clean();
    sprites.clean(MAX_AGE);
}

void CursorTypeList::removeOld() {
    ConfigList::removeOld();
    sprites.removeOld();
}

} // namespace rt4
