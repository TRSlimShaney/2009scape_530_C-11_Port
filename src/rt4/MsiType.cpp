// rt4/MsiType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- MsiType ---------------------------------------------------------------

MsiType::MsiType() {
}

MsiType::~MsiType() {
}

// client!aa.a (BLclient!wa;I)V
void MsiType::decode(jvm::Ref<Buffer> buf, jint id) {
    while (true) {
        jint opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        this->decodeOpcode(opcode, buf, id);
    }
}

// client!aa.a (IB)Lclient!ek;
jvm::Ref<SoftwareIndexedSprite> MsiType::getSprite(jint rotation) {
    jvm::Ref<SoftwareIndexedSprite> sprite = jvm::jcast<SoftwareIndexedSprite>(MsiTypeList::sprites->get((jlong)((rotation << 16) | this->spriteId)));
    if (sprite != nullptr) {
        return sprite;
    }
    MsiTypeList::spritesArchive->isFileReady(this->spriteId);
    sprite = SpriteLoader::loadSoftwareIndexedSprite(this->spriteId, MsiTypeList::spritesArchive);
    if (sprite != nullptr) {
        sprite->adjustPalette(MsiTypeList::redDelta, MsiTypeList::greenDelta, MsiTypeList::blueDelta);
        sprite->innerWidth = sprite->width;
        sprite->innerHeight = sprite->height;
        for (jint i = 0; i < rotation; i++) {
            sprite->flipVertical();
        }
        MsiTypeList::sprites->put(sprite, (jlong)((rotation << 16) | this->spriteId));
    }
    return sprite;
}

// client!aa.a (ILclient!wa;II)V
void MsiType::decodeOpcode(jint opcode, jvm::Ref<Buffer> buf, jint id) {
    if (opcode == 1) {
        this->spriteId = buf->g2();
    } else if (opcode == 2) {
        this->tintColor = buf->g3();
    } else if (opcode == 3) {
        this->stretchToTile = true;
    } else if (opcode == 4) {
        this->spriteId = -1;
    }
}


} // namespace rt4
