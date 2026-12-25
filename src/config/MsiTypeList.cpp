#include "config/MsiTypeList.h"

#include "cache/Js5.h"
#include "config/MsiType.h"
#include "core/Buffer.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

ObjectCache<Ref<MsiType>> MsiTypeList::types(64);
ObjectCache<Ref<SoftwareIndexedSprite>> MsiTypeList::sprites(64);
Ref<Js5> MsiTypeList::archive;
Ref<Js5> MsiTypeList::spritesArchive;
int MsiTypeList::blueDelta;
int MsiTypeList::greenDelta;
int MsiTypeList::redDelta;

Ref<MsiType> MsiTypeList::get(int id) {
    Ref<MsiType> type = types.get((int64_t)id);
    if (type != nullptr) {
        return type;
    }
    JArray<int8_t> data = archive->fetchFile(34, id);
    type = jnew<MsiType>();
    if (data != nullptr) {
        type->decode(jnew<Buffer>(data), id);
    }
    types.put(type, (int64_t)id);
    return type;
}

void MsiTypeList::init(Ref<Js5> js5, Ref<Js5> spriteJs5) {
    spritesArchive = spriteJs5;
    int randA = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    archive = js5;
    int randB = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    archive->getGroupCapacity(34);
    int randC = jvm::d2i((jvm::mathRandom() * 21.0)) - 10;
    int randBase = jvm::d2i((jvm::mathRandom() * 41.0)) - 20;
    blueDelta = randBase + randB;
    greenDelta = randA + randBase;
    redDelta = randBase + randC;
}

void MsiTypeList::clear() {
    types.clear();
    sprites.clear();
}

void MsiTypeList::removeOld() {
    types.removeOld();
    sprites.removeOld();
}

void MsiTypeList::clean() {
    types.clean(5);
    sprites.clean(5);
}

} // namespace rt4
