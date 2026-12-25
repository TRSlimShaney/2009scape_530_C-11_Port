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

jvm::JArray<int> Inv::updatedInventories;
jvm::Ref<JagString> Inv::COL_WHITE;
jvm::Ref<JagString> Inv::COL_GREEN;
jvm::Ref<JagString> Inv::COL_YELLOW;
jvm::Ref<JagString> Inv::COL_END;
int Inv::updatedInventoriesWriterIndex = 0;
jvm::Ref<HashTable> Inv::objectContainerCache;

Inv::Inv() {
    objectIds = jvm::JArray<int>{-1};
    objectStackSizes = jvm::JArray<int>{0};
}

Inv::~Inv() {
}

int Inv::getFreeSpace(int invId) {
    if (invId < 0) {
        return 0;
    }
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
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
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return 0;
    }
    int total = 0;
    for (int i = 0; i < inv->objectIds.length(); i++) {
        if (inv->objectIds[i] >= 0 && ObjTypeList::capacity > inv->objectIds[i]) {
            jvm::Ref<ObjType> objType = ObjTypeList::get(inv->objectIds[i]);
            if (objType->params != nullptr) {
                jvm::Ref<IntNode> param = jvm::jcast<IntNode>(objType->params->get((int64_t)paramId));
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
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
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
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return 0;
    } else if (slot >= 0 && slot < inv->objectStackSizes.length()) {
        return inv->objectStackSizes[slot];
    } else {
        return 0;
    }
}

int Inv::getItemType(int invId, int slot) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        return -1;
    } else if (slot >= 0 && slot < inv->objectIds.length()) {
        return inv->objectIds[slot];
    } else {
        return -1;
    }
}

void Inv::delete_(int invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv != nullptr) {
        inv->unlink();
    }
}

void Inv::clear() {
    objectContainerCache = jvm::jnew<HashTable>(32);
}

void Inv::updateContainer(int objId, int slot, int count, int invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv == nullptr) {
        inv = jvm::jnew<Inv>();
        objectContainerCache->put(inv, (int64_t)invId);
    }
    if (slot >= inv->objectIds.length()) {
        jvm::JArray<int> newIds = jvm::JArray<int>(slot + 1);
        jvm::JArray<int> newCounts = jvm::JArray<int>(slot + 1);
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

jvm::Ref<Sprite> Inv::getObjectSprite(int selected, int id, bool drawText, int count, int shadow) {
    int key = (drawText ? 65536 : 0) + id + (selected << 17) + (shadow << 19);
    int64_t uid = (int64_t)key * INT64_C(3849834839) + (int64_t)count * INT64_C(3147483667);
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(ObjTypeList::objectSpriteCache->get(uid));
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

jvm::Ref<Sprite> Inv::renderObjectSprite(int shadow, bool linked, int id, bool drawText, int state, int stack, bool cert) {
    jvm::Ref<ObjType> objType = ObjTypeList::get(id);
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
    jvm::Ref<SoftwareModel> model = objType->getInvModel();
    if (model == nullptr) {
        return nullptr;
    }
    jvm::Ref<SoftwareSprite> linkedSprite = nullptr;
    if (objType->certtemplate != -1) {
        linkedSprite = jvm::jcast<SoftwareSprite>(renderObjectSprite(0, true, objType->certlink, false, 1, 10, true));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    } else if (objType->lentTemplate != -1) {
        linkedSprite = jvm::jcast<SoftwareSprite>(renderObjectSprite(shadow, true, objType->lentLink, false, state, stack, false));
        if (linkedSprite == nullptr) {
            return nullptr;
        }
    }
    jvm::JArray<int> pixels = SoftwareRaster::pixels;
    int width = SoftwareRaster::width;
    int height = SoftwareRaster::height;
    jvm::JArray<int> clip = jvm::JArray<int>(4);
    SoftwareRaster::saveClip(clip);
    int canvasWidth = 36;
    int canvasHeight = 32;
    jvm::Ref<SoftwareSprite> canvas = jvm::jnew<SoftwareSprite>(canvasWidth, canvasHeight);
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
    return GlRenderer::enabled && !linked ? jvm::Ref<Sprite>(jvm::jnew<GlSprite>(canvas)) : jvm::Ref<Sprite>(canvas);
}

jvm::Ref<JagString> Inv::formatObjAmount(int amount) {
    if (amount < 100000) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COL_YELLOW, JagString::parseInt(amount), COL_END});
    } else if (amount >= 10000000) {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COL_GREEN, JagString::parseInt(amount / 1000000), LocalizedText::MILLION, COL_END});
    } else {
        return JagString::concatenate(jvm::JArray<jvm::Ref<JagString> >{COL_WHITE, JagString::parseInt(amount / 1000), LocalizedText::THOUSAND, COL_END});
    }
}

void Inv::clearContainer(int invId) {
    jvm::Ref<Inv> inv = jvm::jcast<Inv>(objectContainerCache->get((int64_t)invId));
    if (inv != nullptr) {
        for (int i = 0; i < inv->objectIds.length(); i++) {
            inv->objectIds[i] = -1;
            inv->objectStackSizes[i] = 0;
        }
    }
}

// static initializers, in Java's textual order
void Inv::clinit() {
    updatedInventories = jvm::JArray<int>(32);
    COL_WHITE = JagString::parse(jvm::String("<col=ffffff>"));
    COL_GREEN = JagString::parse(jvm::String("<col=00ff80>"));
    COL_YELLOW = JagString::parse(jvm::String("<col=ffff00>"));
    COL_END = JagString::parse(jvm::String("<)4col>"));
    objectContainerCache = jvm::jnew<HashTable>(32);
}

} // namespace rt4
