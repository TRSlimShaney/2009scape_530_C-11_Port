// rt4/CursorType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- CursorType ------------------------------------------------------------

CursorType::CursorType() {
}

CursorType::~CursorType() {
}

// client!ia.a (B)Lclient!mm;
jvm::Ref<SoftwareSprite> CursorType::getSprite() {
    jvm::Ref<SoftwareSprite> sprite = jvm::jcast<SoftwareSprite>(CursorTypeList::sprites->get((jlong)this->spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SoftwareSprite::loadSoftwareAlphaSprite(CursorTypeList::spritesArchive, this->spriteId);
    if (sprite != nullptr) {
        CursorTypeList::sprites->put(sprite, (jlong)this->spriteId);
    }
    return sprite;
}

// client!ia.a (Lclient!wa;IB)V
void CursorType::decode(jvm::Ref<Buffer> buf, jint id) {
    while (true) {
        jint opcode = buf->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(id, opcode, buf);
    }
}

// client!ia.a (IIILclient!wa;)V
void CursorType::decode(jint id, jint opcode, jvm::Ref<Buffer> buf) {
    if (opcode == 1) {
        this->spriteId = buf->g2();
    } else if (opcode == 2) {
        this->hotSpotX = buf->g1();
        this->hotSpotY = buf->g1();
    }
}


} // namespace rt4
