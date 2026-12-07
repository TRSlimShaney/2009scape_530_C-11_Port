// rt4/Inv.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Inv.h"

#include "rt4/Font.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/HashTable.h"
#include "rt4/IntNode.h"
#include "rt4/InvType.h"
#include "rt4/InvTypeList.h"
#include "rt4/JagString.h"
#include "rt4/LocalizedText.h"
#include "rt4/MathUtils.h"
#include "rt4/Node.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/Rasteriser.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareFont.h"
#include "rt4/SoftwareModel.h"
#include "rt4/SoftwareRaster.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Inv -------------------------------------------------------------------

jvm::JArray<jint> Inv::updatedInventories;
jvm::Ref<JagString> Inv::COL_WHITE;
jvm::Ref<JagString> Inv::COL_GREEN;
jvm::Ref<JagString> Inv::COL_YELLOW;
jvm::Ref<JagString> Inv::COL_END;
jint Inv::updatedInventoriesWriterIndex = 0;
jvm::Ref<HashTable> Inv::objectContainerCache;

Inv::Inv() {
    this->objectIds = jvm::JArray<jint>{-1};  // field initializer
    this->objectStackSizes = jvm::JArray<jint>{0};  // field initializer
}

Inv::~Inv() {
}

// client!ba.a (IB)I
jint Inv::getFreeSpace(jint invId) {
    if (invId < 0) {
        return 0;
    }
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        return InvTypeList::get(invId)->size;
    }
    jint freeSpaces = 0;
    for (jint id = 0; id < inv->objectIds.length(); id++) {
        if (inv->objectIds[id] == -1) {
            freeSpaces++;
        }
    }
    return freeSpaces + InvTypeList::get(invId)->size - inv->objectIds.length();
}

// client!od.a (IZII)I
jint Inv::getTotalParam(jboolean multiplyByStack, jint invId, jint paramId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        return 0;
    }
    jint total = 0;
    for (jint i = 0; i < inv->objectIds.length(); i++) {
        if (inv->objectIds[i] >= 0 && ObjTypeList::capacity > inv->objectIds[i]) {
            jvm::Ref<ObjType> objType = ObjTypeList::get(inv->objectIds[i]);
            if (objType->params != nullptr) {
                jvm::Ref<IntNode> param = jvm::jcast<IntNode>(objType->params->get((jlong)paramId));
                if (param != nullptr) {
                    if (multiplyByStack) {
                        total += inv->objectStackSizes[i] * param->value;
                    } else {
                        total += param->value;
                    }
                }
            }
        }
    }
    return total;
}

// client!wj.a (BII)I
jint Inv::getSlotTotal(jint invId, jint objId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        return 0;
    } else if (objId == -1) {
        return 0;
    } else {
        jint total = 0;
        for (jint i = 0; i < inv->objectStackSizes.length(); i++) {
            if (objId == inv->objectIds[i]) {
                total += inv->objectStackSizes[i];
            }
        }
        return total;
    }
}

// client!bm.a (III)I
jint Inv::getItemCount(jint invId, jint slot) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        return 0;
    } else if (slot >= 0 && slot < inv->objectStackSizes.length()) {
        return inv->objectStackSizes[slot];
    } else {
        return 0;
    }
}

// client!be.a (III)I
jint Inv::getItemType(jint invId, jint slot) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        return -1;
    } else if (slot >= 0 && slot < inv->objectIds.length()) {
        return inv->objectIds[slot];
    } else {
        return -1;
    }
}

// client!bc.d (II)V
void Inv::delete_(jint invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv != nullptr) {
        inv->unlink();
    }
}

// client!hn.f (B)V
void Inv::clear() {
    Inv::objectContainerCache = jvm::jnew<HashTable>(32);
}

// client!wl.a (IIIIB)V
void Inv::updateContainer(jint objId, jint slot, jint count, jint invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv == nullptr) {
        inv = jvm::jnew<Inv>();
        Inv::objectContainerCache->put(inv, (jlong)invId);
    }
    if (slot >= inv->objectIds.length()) {
        jvm::JArray<jint> newIds = jvm::JArray<jint>(slot + 1);
        jvm::JArray<jint> newCounts = jvm::JArray<jint>(slot + 1);
        jint i = 0;
        for (i = 0; i < inv->objectIds.length(); i++) {
            newIds[i] = inv->objectIds[i];
            newCounts[i] = inv->objectStackSizes[i];
        }
        for (i = inv->objectIds.length(); i < slot; i++) {
            newIds[i] = -1;
            newCounts[i] = 0;
        }
        inv->objectIds = newIds;
        inv->objectStackSizes = newCounts;
    }
    inv->objectIds[slot] = objId;
    inv->objectStackSizes[slot] = count;
}

// client!pf.a (IIZIII)Lclient!qf;
jvm::Ref<Sprite> Inv::getObjectSprite(jint selected, jint id, jboolean drawText, jint count, jint shadow) {
    jint key = (drawText ? 65536 : 0) + id + (selected << 17) + (shadow << 19);
    jlong uid = (jlong)key * INT64_C(3849834839) + (jlong)count * INT64_C(3147483667);
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(ObjTypeList::objectSpriteCache->get(uid));
    if (sprite != nullptr) {
        return sprite;
    }
    Rasteriser::textureHasTransparency = false;
    sprite = Inv::renderObjectSprite(shadow, false, id, drawText, selected, count, false);
    if (sprite != nullptr && !Rasteriser::textureHasTransparency) {
        ObjTypeList::objectSpriteCache->put(sprite, uid);
    }
    return sprite;
}

// client!na.a (IBZIZIIZ)Lclient!qf;
jvm::Ref<Sprite> Inv::renderObjectSprite(jint shadow, jboolean linked, jint id, jboolean drawText, jint state, jint stack, jboolean cert) {
    jvm::Ref<ObjType> objType = ObjTypeList::get(id);
    if (stack > 1 && objType->countobj != nullptr) {
        jint stackId = -1;
        for (jint i = 0; i < 10; i++) {
            if (stack >= objType->countco[i] && objType->countco[i] != 0) {
                stackId = objType->countobj[i];
            }
        }
        if (stackId != -1) {
            objType = ObjTypeList::get(stackId);
        }
    }
    jvm::Ref<SoftwareModel> model = objType->getInvModel();
    if (model == nullptr) {
        return nullptr;
    }
    jvm::Ref<SoftwareSprite> linkedSprite = nullptr;
    if (objType->certtemplate != -1) {
        linkedSprite = jvm::jcast<SoftwareSprite>(Inv::renderObjectSprite(0, true, objType->certlink, false, 1, 10, true));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    } else if (objType->lentTemplate != -1) {
        linkedSprite = jvm::jcast<SoftwareSprite>(Inv::renderObjectSprite(shadow, true, objType->lentLink, false, state, stack, false));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    }
    jvm::JArray<jint> pixels = SoftwareRaster::pixels;
    jint width = SoftwareRaster::width;
    jint height = SoftwareRaster::height;
    jvm::JArray<jint> clip = jvm::JArray<jint>(4);
    SoftwareRaster::saveClip(clip);
    jint canvasWidth = 36;
    jint canvasHeight = 32;
    jvm::Ref<SoftwareSprite> canvas = jvm::jnew<SoftwareSprite>(canvasWidth, canvasHeight);
    SoftwareRaster::setSize(canvas->pixels, canvasWidth, canvasHeight);
    Rasteriser::prepare();
    Rasteriser::setBounds(16, 16);
    Rasteriser::jagged = false;
    jint zoom = objType->zoom2d;
    if (cert) {
        zoom = jvm::d2i(((jdouble)zoom * 1.5));
    } else if (state == 2) {
        zoom = jvm::d2i(((jdouble)zoom * 1.04));
    }
    jint pitchcos = (MathUtils::cos[objType->xAngle2D] * zoom) >> 16;
    jint pitchsin = (MathUtils::sin[objType->xAngle2D] * zoom) >> 16;
    model->setCamera(objType->yAngle2D, objType->zAngle2D, objType->xAngle2D, objType->xOffset2D, pitchsin + objType->yOffset2D - model->getMinY() / 2, objType->yOffset2D + pitchcos, INT64_C(-1));
    if (state >= 1) {
        canvas->drawOutline(1);
        if (state >= 2) {
            canvas->drawOutline(16777215);
        }
        SoftwareRaster::setSize(canvas->pixels, canvasWidth, canvasHeight);
    }
    if (shadow != 0) {
        canvas->drawShadow(shadow);
    }
    if (objType->certtemplate != -1) {
        linkedSprite->render(0, 0);
    } else if (objType->lentTemplate != -1) {
        SoftwareRaster::setSize(linkedSprite->pixels, canvasWidth, canvasHeight);
        canvas->render(0, 0);
        canvas = linkedSprite;
    }
    if (drawText && ((objType->stackable == 1) || (stack != 1)) && stack != -1) {
        ObjTypeList::font->renderLeft(Inv::formatObjAmount(stack), 0, 9, 16776960, 1);
    }
    SoftwareRaster::setSize(pixels, width, height);
    SoftwareRaster::restoreClip(clip);
    Rasteriser::prepare();
    Rasteriser::jagged = true;
    return GlRenderer::enabled && !linked ? jvm::Ref<Sprite>(jvm::jnew<GlSprite>(canvas)) : jvm::Ref<Sprite>(canvas);
}

// client!eb.b (II)Lclient!na;
jvm::Ref<JagString> Inv::formatObjAmount(jint amount) {
    if (amount < 100000) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Inv::COL_YELLOW, JagString::parseInt(amount), Inv::COL_END});
    } else if (amount >= 10000000) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Inv::COL_GREEN, JagString::parseInt(amount / 1000000), LocalizedText::MILLION, Inv::COL_END});
    } else {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{Inv::COL_WHITE, JagString::parseInt(amount / 1000), LocalizedText::THOUSAND, Inv::COL_END});
    }
}

// client!bd.a (BI)V
void Inv::clearContainer(jint invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(Inv::objectContainerCache->get((jlong)invId));
    if (inv != nullptr) {
        for (jint i = 0; i < inv->objectIds.length(); i++) {
            inv->objectIds[i] = -1;
            inv->objectStackSizes[i] = 0;
        }
    }
}

// static initializers, in Java's textual order
void Inv::clinit() {
    updatedInventories = jvm::JArray<jint>(32);
    COL_WHITE = JagString::parse(jvm::String("<col=ffffff>"));
    COL_GREEN = JagString::parse(jvm::String("<col=00ff80>"));
    COL_YELLOW = JagString::parse(jvm::String("<col=ffff00>"));
    COL_END = JagString::parse(jvm::String("<)4col>"));
    objectContainerCache = jvm::jnew<HashTable>(32);
}


} // namespace rt4
