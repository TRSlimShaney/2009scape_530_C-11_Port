#include "config/CursorType.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "config/CursorTypeList.h"
#include "core/Buffer.h"
#include "core/Object.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

Ref<SoftwareSprite> CursorType::getSprite(Client& client) {
    Ref<SoftwareSprite> sprite = client.cursorTypes.sprites.get((int64_t)spriteId);
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SpriteFile(client.cursorTypes.spritesArchive, spriteId).softwareAlphaSprite();
    if (sprite != nullptr) {
        client.cursorTypes.sprites.put(sprite, (int64_t)spriteId);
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
