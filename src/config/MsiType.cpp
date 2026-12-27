#include "config/MsiType.h"

#include "client/Client.h"
#include <cstdint>

#include "cache/Js5.h"
#include "config/MsiTypeList.h"
#include "core/Buffer.h"
#include "core/Object.h"
#include "graphics/IndexedSprite.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SpriteFile.h"

namespace rt4 {

Ref<SoftwareIndexedSprite> MsiType::getSprite(int rotation) {
    Ref<SoftwareIndexedSprite> sprite = theClient().msiTypes.sprites.get((int64_t)((rotation << 16) | spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    theClient().msiTypes.spritesArchive->isFileReady(spriteId);
    sprite = SpriteFile(theClient().msiTypes.spritesArchive, spriteId).softwareIndexedSprite();
    if (sprite != nullptr) {
        sprite->adjustPalette(theClient().msiTypes.redDelta, theClient().msiTypes.greenDelta, theClient().msiTypes.blueDelta);
        sprite->innerWidth = sprite->width;
        sprite->innerHeight = sprite->height;
        for (int i = 0; i < rotation; i++) {
            sprite->rotate();
        }
        theClient().msiTypes.sprites.put(sprite, (int64_t)((rotation << 16) | spriteId));
    }
    return sprite;
}

void MsiType::decodeField(int field, Buffer& buffer) {
    if (field == 1) {
        spriteId = buffer.g2();
    } else if (field == 2) {
        tintColor = buffer.g3();
    } else if (field == 3) {
        stretchToTile = true;
    } else if (field == 4) {
        spriteId = -1;
    }
}

} // namespace rt4
