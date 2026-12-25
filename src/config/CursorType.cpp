#include "config/CursorType.h"

#include "cache/Js5.h"
#include "config/CursorTypeList.h"
#include "core/Buffer.h"
#include "graphics/SoftwareSprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftwareSprite> CursorType::getSprite() {
    Ref<SoftwareSprite> sprite = CursorTypeList::sprites.get((int64_t)spriteId);
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SoftwareSprite::loadSoftwareAlphaSprite(CursorTypeList::spritesArchive, spriteId);
    if (sprite != nullptr) {
        CursorTypeList::sprites.put(sprite, (int64_t)spriteId);
    }
    return sprite;
}

void CursorType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        spriteId = buffer.g2();
    } else if (field == 2) {
        hotSpotX = buffer.g1();
        hotSpotY = buffer.g1();
    }
}

} // namespace rt4
