#include "rt4/MsiType.h"

#include "rt4/Buffer.h"
#include "rt4/IndexedSprite.h"
#include "rt4/Js5.h"
#include "rt4/MsiTypeList.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

MsiType::MsiType() {
}

MsiType::~MsiType() {
}

void MsiType::decode(jvm::Ref<Buffer> buf, int id) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decodeOpcode(opcode, buf, id);
    }
}

jvm::Ref<SoftwareIndexedSprite> MsiType::getSprite(int rotation) {
    jvm::Ref<SoftwareIndexedSprite> sprite = jvm::jcast<SoftwareIndexedSprite>(MsiTypeList::sprites->get((int64_t)((rotation << 16) | spriteId)));
    if (sprite != nullptr) {
        return sprite;
    }
    MsiTypeList::spritesArchive->isFileReady(spriteId);
    sprite = SpriteLoader::loadSoftwareIndexedSprite(spriteId, MsiTypeList::spritesArchive);
    if (sprite != nullptr) {
        sprite->adjustPalette(MsiTypeList::redDelta, MsiTypeList::greenDelta, MsiTypeList::blueDelta);
        sprite->innerWidth = sprite->width;
        sprite->innerHeight = sprite->height;
        for (int i = 0; i < rotation; i++) {
            sprite->flipVertical();
        }
        MsiTypeList::sprites->put(sprite, (int64_t)((rotation << 16) | spriteId));
    }
    return sprite;
}

void MsiType::decodeOpcode(int opcode, jvm::Ref<Buffer> buf, int id) {
    if (opcode == 1) {
        spriteId = buf->g2();
    } else if (opcode == 2) {
        tintColor = buf->g3();
    } else if (opcode == 3) {
        stretchToTile = true;
    } else if (opcode == 4) {
        spriteId = -1;
    }
}

} // namespace rt4
