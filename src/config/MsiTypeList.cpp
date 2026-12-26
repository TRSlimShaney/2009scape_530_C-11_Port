#include "config/MsiTypeList.h"

#include "config/ConfigList.inl"
#include "config/MsiType.h"
#include "core/Object.h"
#include "core/Random.h"
#include "graphics/SoftwareIndexedSprite.h"

namespace rt4 {

template class ConfigList<MsiTypeList, MsiType>;

ObjectCache<Ref<SoftwareIndexedSprite>> MsiTypeList::sprites(64);
Ref<Js5> MsiTypeList::spritesArchive;
int MsiTypeList::blueDelta;
int MsiTypeList::greenDelta;
int MsiTypeList::redDelta;

void MsiTypeList::init(const Ref<Js5>& js5, const Ref<Js5>& spriteJs5) {
    archive = js5;
    spritesArchive = spriteJs5;
    const int green = (int)(randomDouble() * 21.0) - 10;
    const int blue = (int)(randomDouble() * 21.0) - 10;
    const int red = (int)(randomDouble() * 21.0) - 10;
    const int all = (int)(randomDouble() * 41.0) - 20;
    blueDelta = all + blue;
    greenDelta = all + green;
    redDelta = all + red;
}

void MsiTypeList::clear() {
    ConfigList::clear();
    sprites.clear();
}

void MsiTypeList::clean() {
    ConfigList::clean();
    sprites.clean(MAX_AGE);
}

void MsiTypeList::removeOld() {
    ConfigList::removeOld();
    sprites.removeOld();
}

} // namespace rt4
