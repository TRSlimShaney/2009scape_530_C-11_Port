#include "rt4/CursorType.h"

#include "rt4/Buffer.h"
#include "rt4/CursorTypeList.h"
#include "rt4/Js5.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

CursorType::CursorType() {
}

CursorType::~CursorType() {
}

jvm::Ref<SoftwareSprite> CursorType::getSprite() {
    jvm::Ref<SoftwareSprite> sprite = jvm::jcast<SoftwareSprite>(CursorTypeList::sprites->get((int64_t)spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SoftwareSprite::loadSoftwareAlphaSprite(CursorTypeList::spritesArchive, spriteId);
    if (sprite != nullptr) {
        CursorTypeList::sprites->put(sprite, (int64_t)spriteId);
    }
    return sprite;
}

void CursorType::decode(jvm::Ref<Buffer> buf, int id) {
    while (true) {
        int opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        decode(id, opcode, buf);
    }
}

void CursorType::decode(int id, int opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 1) {
        spriteId = buf->g2();
    } else if (opcode == 2) {
        hotSpotX = buf->g1();
        hotSpotY = buf->g1();
    }
}

} // namespace rt4
