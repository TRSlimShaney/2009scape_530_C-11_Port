#include "config/CursorType.h"

#include "cache/Js5.h"
#include "config/CursorTypeList.h"
#include "core/Buffer.h"
#include "core/SoftLruHashTable.h"
#include "graphics/SoftwareSprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

Ref<SoftwareSprite> CursorType::getSprite() {
    Ref<SoftwareSprite> sprite = jcast<SoftwareSprite>(CursorTypeList::sprites->get((int64_t)spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SoftwareSprite::loadSoftwareAlphaSprite(CursorTypeList::spritesArchive, spriteId);
    if (sprite != nullptr) {
        CursorTypeList::sprites->put(sprite, (int64_t)spriteId);
    }
    return sprite;
}

void CursorType::decode(Ref<Buffer> buf, int id) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decode(id, opcode, buf);
    }
}

void CursorType::decode(int id, int opcode, Ref<Buffer> buf) {
    if (opcode == 1) {
        spriteId = buf->g2();
    } else if (opcode == 2) {
        hotSpotX = buf->g1();
        hotSpotY = buf->g1();
    }
}

} // namespace rt4
