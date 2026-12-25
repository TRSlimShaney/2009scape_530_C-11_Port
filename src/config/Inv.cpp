#include "config/Inv.h"

#include "config/InvType.h"
#include "config/InvTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "core/HashTable.h"
#include "core/IntNode.h"
#include "core/JagString.h"
#include "core/LocalizedText.h"
#include "core/MathUtils.h"
#include "core/Node.h"
#include "core/SoftLruHashTable.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/GlSprite.h"
#include "graphics/Rasteriser.h"
#include "graphics/SoftwareFont.h"
#include "graphics/SoftwareModel.h"
#include "graphics/SoftwareRaster.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

JArray<int> Inv::updatedInventories;
Ref<JagString> Inv::COL_WHITE;
Ref<JagString> Inv::COL_GREEN;
Ref<JagString> Inv::COL_YELLOW;
Ref<JagString> Inv::COL_END;
int Inv::updatedInventoriesWriterIndex = 0;
Ref<HashTable> Inv::objectContainerCache;

Inv::Inv() {
    objectIds = JArray<int>{-1};
    objectStackSizes = JArray<int>{0};
}

int Inv::getFreeSpace(int invId) {
    if (invId < 0) {
        return 0;
    }
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return InvTypeList::get(invId)->size;
    }
    int freeSpaces = 0;
    for (int id = 0; id < inv->objectIds.length(); id++) {
        if (inv->objectIds[id] == -1) {
            freeSpaces++;
        }
    }
    return freeSpaces + InvTypeList::get(invId)->size - inv->objectIds.length();
}

int Inv::getTotalParam(bool multiplyByStack, int invId, int paramId) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return 0;
    }
    int total = 0;
    for (int i = 0; i < inv->objectIds.length(); i++) {
        if (inv->objectIds[i] >= 0 && ObjTypeList::capacity > inv->objectIds[i]) {
            Ref<ObjType> objType = ObjTypeList::get(inv->objectIds[i]);
            if (objType->params != nullptr) {
                Ref<IntNode> param = jcast<IntNode>(objType->params->get((int64_t)paramId));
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

int Inv::getSlotTotal(int invId, int objId) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return 0;
    } else if (objId == -1) {
        return 0;
    } else {
        int total = 0;
        for (int i = 0; i < inv->objectStackSizes.length(); i++) {
            if (objId == inv->objectIds[i]) {
                total += inv->objectStackSizes[i];
            }
        }
        return total;
    }
}

int Inv::getItemCount(int invId, int slot) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return 0;
    } else if (slot >= 0 && slot < inv->objectStackSizes.length()) {
        return inv->objectStackSizes[slot];
    } else {
        return 0;
    }
}

int Inv::getItemType(int invId, int slot) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return -1;
    } else if (slot >= 0 && slot < inv->objectIds.length()) {
        return inv->objectIds[slot];
    } else {
        return -1;
    }
}

void Inv::delete_(int invId) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv != nullptr) {
        inv->unlink();
    }
}

void Inv::clear() {
    objectContainerCache = jnew<HashTable>(32);
}

void Inv::updateContainer(int objId, int slot, int count, int invId) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        inv = jnew<Inv>();
        objectContainerCache->put(inv, (int64_t)invId);
    }
    if (slot >= inv->objectIds.length()) {
        JArray<int> newIds = JArray<int>(slot + 1);
        JArray<int> newCounts = JArray<int>(slot + 1);
        int i = 0;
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

Ref<Sprite> Inv::getObjectSprite(int selected, int id, bool drawText, int count, int shadow) {
    int key = (drawText ? 65536 : 0) + id + (selected << 17) + (shadow << 19);
    int64_t uid = (int64_t)key * INT64_C(3849834839) + (int64_t)count * INT64_C(3147483667);
    Ref<Sprite> sprite = jcast<Sprite>(ObjTypeList::objectSpriteCache->get(uid));
    if (sprite != nullptr) {
        return sprite;
    }
    Rasteriser::textureHasTransparency = false;
    sprite = renderObjectSprite(shadow, false, id, drawText, selected, count, false);
    if (sprite != nullptr && !Rasteriser::textureHasTransparency) {
        ObjTypeList::objectSpriteCache->put(sprite, uid);
    }
    return sprite;
}

Ref<Sprite> Inv::renderObjectSprite(int shadow, bool linked, int id, bool drawText, int state, int stack, bool cert) {
    Ref<ObjType> objType = ObjTypeList::get(id);
    if (stack > 1 && objType->countobj != nullptr) {
        int stackId = -1;
        for (int i = 0; i < 10; i++) {
            if (stack >= objType->countco[i] && objType->countco[i] != 0) {
                stackId = objType->countobj[i];
            }
        }
        if (stackId != -1) {
            objType = ObjTypeList::get(stackId);
        }
    }
    Ref<SoftwareModel> model = objType->getInvModel();
    if (model == nullptr) {
        return nullptr;
    }
    Ref<SoftwareSprite> linkedSprite = nullptr;
    if (objType->certtemplate != -1) {
        linkedSprite = jcast<SoftwareSprite>(renderObjectSprite(0, true, objType->certlink, false, 1, 10, true));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    } else if (objType->lentTemplate != -1) {
        linkedSprite = jcast<SoftwareSprite>(renderObjectSprite(shadow, true, objType->lentLink, false, state, stack, false));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    }
    JArray<int> pixels = SoftwareRaster::pixels;
    int width = SoftwareRaster::width;
    int height = SoftwareRaster::height;
    JArray<int> clip = JArray<int>(4);
    SoftwareRaster::saveClip(clip);
    int canvasWidth = 36;
    int canvasHeight = 32;
    Ref<SoftwareSprite> canvas = jnew<SoftwareSprite>(canvasWidth, canvasHeight);
    SoftwareRaster::setSize(canvas->pixels, canvasWidth, canvasHeight);
    Rasteriser::prepare();
    Rasteriser::setBounds(16, 16);
    Rasteriser::jagged = false;
    int zoom = objType->zoom2d;
    if (cert) {
        zoom = jvm::d2i(((double)zoom * 1.5));
    } else if (state == 2) {
        zoom = jvm::d2i(((double)zoom * 1.04));
    }
    int pitchcos = (MathUtils::cos[objType->xAngle2D] * zoom) >> 16;
    int pitchsin = (MathUtils::sin[objType->xAngle2D] * zoom) >> 16;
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
        ObjTypeList::font->renderLeft(formatObjAmount(stack), 0, 9, 16776960, 1);
    }
    SoftwareRaster::setSize(pixels, width, height);
    SoftwareRaster::restoreClip(clip);
    Rasteriser::prepare();
    Rasteriser::jagged = true;
    return GlRenderer::enabled && !linked ? Ref<Sprite>(jnew<GlSprite>(canvas)) : Ref<Sprite>(canvas);
}

Ref<JagString> Inv::formatObjAmount(int amount) {
    if (amount < 100000) {
        return JagString::concatenate(JArray<Ref<JagString>>{COL_YELLOW, JagString::parseInt(amount), COL_END});
    } else if (amount >= 10000000) {
        return JagString::concatenate(JArray<Ref<JagString>>{COL_GREEN, JagString::parseInt(amount / 1000000), LocalizedText::MILLION, COL_END});
    } else {
        return JagString::concatenate(JArray<Ref<JagString>>{COL_WHITE, JagString::parseInt(amount / 1000), LocalizedText::THOUSAND, COL_END});
    }
}

void Inv::clearContainer(int invId) {
    Ref<Inv> inv = jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv != nullptr) {
        for (int i = 0; i < inv->objectIds.length(); i++) {
            inv->objectIds[i] = -1;
            inv->objectStackSizes[i] = 0;
        }
    }
}

void Inv::clinit() {
    updatedInventories = JArray<int>(32);
    COL_WHITE = JagString::text("<col=ffffff>");
    COL_GREEN = JagString::text("<col=00ff80>");
    COL_YELLOW = JagString::text("<col=ffff00>");
    COL_END = JagString::text("</col>");
    objectContainerCache = jnew<HashTable>(32);
}

} // namespace rt4
