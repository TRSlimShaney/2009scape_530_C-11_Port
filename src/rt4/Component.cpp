// rt4/Component.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/Component.h"

#include "rt4/Buffer.h"
#include "rt4/Font.h"
#include "rt4/GlAlphaSprite.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlSprite.h"
#include "rt4/IndexedSprite.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/LocalizedText.h"
#include "rt4/Model.h"
#include "rt4/NpcType.h"
#include "rt4/NpcTypeList.h"
#include "rt4/ObjType.h"
#include "rt4/ObjTypeList.h"
#include "rt4/PlayerAppearance.h"
#include "rt4/RawModel.h"
#include "rt4/SeqType.h"
#include "rt4/ServerActiveProperties.h"
#include "rt4/SoftLruHashTable.h"
#include "rt4/SoftwareAlphaSprite.h"
#include "rt4/SoftwareIndexedSprite.h"
#include "rt4/SoftwareSprite.h"
#include "rt4/Sprite.h"
#include "rt4/SpriteLoader.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- Component -------------------------------------------------------------

jvm::Ref<SoftLruHashTable> Component::sprites;
jvm::Ref<SoftLruHashTable> Component::models;
jvm::Ref<SoftLruHashTable> Component::fonts;
jboolean Component::loadFailed = false;
jvm::Ref<JagString> Component::EMPTY_STRING;
jvm::Ref<ServerActiveProperties> Component::DEFAULT_SERVER_ACTIVE_PROPERTIES;

Component::Component() {
    this->optionSuffix = Component::EMPTY_STRING;  // field initializer
    this->properties = Component::DEFAULT_SERVER_ACTIVE_PROPERTIES;  // field initializer
    this->text = Component::EMPTY_STRING;  // field initializer
    this->optionBase = Component::EMPTY_STRING;  // field initializer
    this->optionCircumfix = Component::EMPTY_STRING;  // field initializer
    this->activeText = Component::EMPTY_STRING;  // field initializer
    this->option = LocalizedText::OK;  // field initializer
}

Component::~Component() {
}

// client!ec.a (II)V
void Component::clean() {
    Component::sprites->clean(50);
    Component::models->clean(50);
    Component::fonts->clean(50);
}

// client!lh.d (B)V
void Component::clear() {
    Component::sprites->clear();
    Component::models->clear();
    Component::fonts->clear();
}

// client!da.h (B)V
void Component::removeSoft() {
    Component::sprites->removeSoft();
    Component::models->removeSoft();
    Component::fonts->removeSoft();
}

// client!be.a (IIB)V
void Component::setDragTarget(jint index, jint target) {
    if ((this->dragTargets == nullptr) || (this->dragTargets.length() <= index)) {
        jvm::JArray<jint> newTargets = jvm::JArray<jint>(index + 1);
        if (this->dragTargets != nullptr) {
            jint i = 0;
            for (i = 0; i < this->dragTargets.length(); i++) {
                newTargets[i] = this->dragTargets[i];
            }
            for (i = this->dragTargets.length(); i < index; i++) {
                newTargets[i] = -1;
            }
        }
        this->dragTargets = newTargets;
    }
    this->dragTargets[index] = target;
}

// client!be.a (I)Z
jboolean Component::buildClickMask() {
    if (this->clickMaskStart != nullptr) {
        return true;
    }
    jvm::Ref<SoftwareIndexedSprite> sprite = SpriteLoader::loadSoftwareIndexedSprite(this->spriteId, InterfaceList::spriteProvider);
    if (sprite == nullptr) {
        return false;
    }
    sprite->trim();
    this->clickMaskStart = jvm::JArray<jint>(sprite->height);
    this->clickMaskWidth = jvm::JArray<jint>(sprite->height);
    for (jint y = 0; y < sprite->height; y++) {
        jint startX = 0;
        jint endX = sprite->width;
        jint x = 0;
        for (x = 0; x < sprite->width; x++) {
            if (sprite->pixels[sprite->width * y + x] != 0) {
                startX = x;
                break;
            }
        }
        for (x = startX; x < sprite->width; x++) {
            if (sprite->pixels[y * sprite->width + x] == 0) {
                endX = x;
                break;
            }
        }
        this->clickMaskStart[y] = startX;
        this->clickMaskWidth[y] = endX - startX;
    }
    return true;
}

// client!be.a (BLclient!na;I)V
void Component::setOp(jvm::Ref<JagString> op, jint index) {
    if ((this->ops == nullptr) || (this->ops.length() <= index)) {
        jvm::JArray<jvm::Ref<JagString> > newOps = jvm::JArray<jvm::Ref<JagString> >(index + 1);
        if (this->ops != nullptr) {
            for (jint i = 0; i < this->ops.length(); i++) {
                newOps[i] = this->ops[i];
            }
        }
        this->ops = newOps;
    }
    this->ops[index] = op;
}

// client!be.a (ILclient!wa;)V
void Component::decodeIf1(jvm::Ref<Buffer> buffer) {
    this->if3 = false;
    this->type = buffer->g1();
    this->buttonType = buffer->g1();
    this->clientCode = buffer->g2();
    this->baseX = buffer->g2b();
    this->baseY = buffer->g2b();
    this->baseWidth = buffer->g2();
    this->baseHeight = buffer->g2();
    this->dynamicWidthValue = (jbyte)0;
    this->dynamicHeightValue = (jbyte)0;
    this->yMode = (jbyte)0;
    this->xMode = (jbyte)0;
    this->alpha = buffer->g1();
    this->overlayer = buffer->g2();
    if (this->overlayer == 65535) {
        this->overlayer = -1;
    } else {
        this->overlayer += this->id & -65536;
    }
    this->hoverOverlayer = buffer->g2();
    if (this->hoverOverlayer == 65535) {
        this->hoverOverlayer = -1;
    }
    jint numComparisons = buffer->g1();
    jint numScripts = 0;
    if (numComparisons > 0) {
        this->cs1ComparisonOperands = jvm::JArray<jint>(numComparisons);
        this->cs1ComparisonOpcodes = jvm::JArray<jint>(numComparisons);
        for (numScripts = 0; numScripts < numComparisons; numScripts++) {
            this->cs1ComparisonOpcodes[numScripts] = buffer->g1();
            this->cs1ComparisonOperands[numScripts] = buffer->g2();
        }
    }
    numScripts = buffer->g1();
    jint scriptIdx = 0;
    jint scriptLen = 0;
    jint j = 0;
    if (numScripts > 0) {
        this->cs1Scripts = jvm::JArray<jvm::JArray<jint> >(numScripts);
        for (scriptIdx = 0; scriptIdx < numScripts; scriptIdx++) {
            scriptLen = buffer->g2();
            this->cs1Scripts[scriptIdx] = jvm::JArray<jint>(scriptLen);
            for (j = 0; j < scriptLen; j++) {
                this->cs1Scripts[scriptIdx][j] = buffer->g2();
                if (this->cs1Scripts[scriptIdx][j] == 65535) {
                    this->cs1Scripts[scriptIdx][j] = -1;
                }
            }
        }
    }
    if (this->type == 0) {
        this->scrollMaxV = buffer->g2();
        this->hidden = buffer->g1() == 1;
    }
    if (this->type == 1) {
        buffer->g2();
        buffer->g1();
    }
    scriptIdx = 0;
    if (this->type == 2) {
        this->dynamicHeightValue = (jbyte)3;
        this->objCounts = jvm::JArray<jint>(this->baseWidth * this->baseHeight);
        this->objTypes = jvm::JArray<jint>(this->baseHeight * this->baseWidth);
        this->dynamicWidthValue = (jbyte)3;
        scriptLen = buffer->g1();
        j = buffer->g1();
        if (scriptLen == 1) {
            scriptIdx = 268435456;
        }
        jint usable = buffer->g1();
        if (j == 1) {
            scriptIdx |= 0x40000000;
        }
        if (usable == 1) {
            scriptIdx |= JINT_MIN;
        }
        jint usableOnSelf = buffer->g1();
        if (usableOnSelf == 1) {
            scriptIdx |= 0x20000000;
        }
        this->invMarginX = buffer->g1();
        this->invMarginY = buffer->g1();
        this->invOffsetY = jvm::JArray<jint>(20);
        this->invOffsetX = jvm::JArray<jint>(20);
        this->invSprite = jvm::JArray<jint>(20);
        jint i = 0;
        for (i = 0; i < 20; i++) {
            jint hasSprite = buffer->g1();
            if (hasSprite == 1) {
                this->invOffsetX[i] = buffer->g2b();
                this->invOffsetY[i] = buffer->g2b();
                this->invSprite[i] = buffer->g4();
            } else {
                this->invSprite[i] = -1;
            }
        }
        this->invOptions = jvm::JArray<jvm::Ref<JagString> >(5);
        for (i = 0; i < 5; i++) {
            jvm::Ref<JagString> invOption = buffer->gjstr();
            if (invOption->length() > 0) {
                this->invOptions[i] = invOption;
                scriptIdx |= jvm::ishl(0x1, (i + 23));
            }
        }
    }
    if (this->type == 3) {
        this->filled = buffer->g1() == 1;
    }
    if ((this->type == 4) || (this->type == 1)) {
        this->halign = buffer->g1();
        this->valign = buffer->g1();
        this->vpadding = buffer->g1();
        this->font = buffer->g2();
        if (this->font == 65535) {
            this->font = -1;
        }
        this->shadowed = buffer->g1() == 1;
    }
    if (this->type == 4) {
        this->text = buffer->gjstr();
        this->activeText = buffer->gjstr();
    }
    if ((this->type == 1) || (this->type == 3) || (this->type == 4)) {
        this->color = buffer->g4();
    }
    if ((this->type == 3) || (this->type == 4)) {
        this->activeColor = buffer->g4();
        this->overColor = buffer->g4();
        this->activeOverColor = buffer->g4();
    }
    if (this->type == 5) {
        this->spriteId = buffer->g4();
        this->activeSpriteId = buffer->g4();
    }
    if (this->type == 6) {
        this->modelType = 1;
        this->modelId = buffer->g2();
        if (this->modelId == 65535) {
            this->modelId = -1;
        }
        this->activeModelType = 1;
        this->activeModelId = buffer->g2();
        if (this->activeModelId == 65535) {
            this->activeModelId = -1;
        }
        this->modelSeqId = buffer->g2();
        if (this->modelSeqId == 65535) {
            this->modelSeqId = -1;
        }
        this->activeModelSeqId = buffer->g2();
        if (this->activeModelSeqId == 65535) {
            this->activeModelSeqId = -1;
        }
        this->modelZoom = buffer->g2();
        this->modelXAngle = buffer->g2();
        this->modelYAngle = buffer->g2();
    }
    if (this->type == 7) {
        this->dynamicHeightValue = (jbyte)3;
        this->dynamicWidthValue = (jbyte)3;
        this->objCounts = jvm::JArray<jint>(this->baseHeight * this->baseWidth);
        this->objTypes = jvm::JArray<jint>(this->baseWidth * this->baseHeight);
        this->halign = buffer->g1();
        this->font = buffer->g2();
        if (this->font == 65535) {
            this->font = -1;
        }
        this->shadowed = buffer->g1() == 1;
        this->color = buffer->g4();
        this->invMarginX = buffer->g2b();
        this->invMarginY = buffer->g2b();
        jint invHasOptions = buffer->g1();
        if (invHasOptions == 1) {
            scriptIdx |= 0x40000000;
        }
        this->invOptions = jvm::JArray<jvm::Ref<JagString> >(5);
        for (jint i = 0; i < 5; i++) {
            jvm::Ref<JagString> invOption = buffer->gjstr();
            if (invOption->length() > 0) {
                this->invOptions[i] = invOption;
                scriptIdx |= jvm::ishl(0x1, (i + 23));
            }
        }
    }
    if (this->type == 8) {
        this->text = buffer->gjstr();
    }
    if ((this->buttonType == 2) || (this->type == 2)) {
        this->optionCircumfix = buffer->gjstr();
        this->optionSuffix = buffer->gjstr();
        scriptLen = buffer->g2() & 0x3F;
        scriptIdx |= scriptLen << 11;
    }
    if ((this->buttonType == 1) || (this->buttonType == 4) || (this->buttonType == 5) || (this->buttonType == 6)) {
        this->option = buffer->gjstr();
        if (this->option->length() == 0) {
            if (this->buttonType == 1) {
                this->option = LocalizedText::OK;
            }
            if (this->buttonType == 4) {
                this->option = LocalizedText::SELECT;
            }
            if (this->buttonType == 5) {
                this->option = LocalizedText::SELECT;
            }
            if (this->buttonType == 6) {
                this->option = LocalizedText::CONTINUE;
            }
        }
    }
    if ((this->buttonType == 1) || (this->buttonType == 4) || (this->buttonType == 5)) {
        scriptIdx |= 0x400000;
    }
    if (this->buttonType == 6) {
        scriptIdx |= 0x1;
    }
    this->properties = jvm::jnew<ServerActiveProperties>(scriptIdx, -1);
}

// client!be.a (ZI)Lclient!qf;
jvm::Ref<Sprite> Component::getInvSprite(jint index) {
    Component::loadFailed = false;
    if ((index < 0) || (index >= this->invSprite.length())) {
        return nullptr;
    }
    jint spriteId = this->invSprite[index];
    if (spriteId == -1) {
        return nullptr;
    }
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(Component::sprites->get((jlong)spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SpriteLoader::loadSprites(spriteId, InterfaceList::spriteProvider);
    if (sprite == nullptr) {
        Component::loadFailed = true;
    } else {
        Component::sprites->put(sprite, (jlong)spriteId);
    }
    return sprite;
}

// client!be.b (ILclient!wa;)[Ljava/lang/Object;
jvm::JArray<jvm::Ref<jvm::JObject> > Component::decodeEventHandler(jvm::Ref<Buffer> buffer) {
    RT4_NOT_PORTED("Component.decodeEventHandler(Buffer)");
    /* Java:
    {
        int count = buffer.g1();
        if (count == 0) {
            return null;
        }
        Object[] result = new Object[count];
        for (int i = 0; i < count; i++) {
            int valueType = buffer.g1();
            if (valueType == 0) {
                result[i] = Integer.valueOf(buffer.g4());
            } else if (valueType == 1) {
                result[i] = buffer.gjstr();
            }
        }
        this.hasEventHandlers = true;
        return result;
    }
    */
}

// client!be.a (Lclient!wa;Z)[I
jvm::JArray<jint> Component::decodeTriggers(jvm::Ref<Buffer> buffer) {
    jint count = buffer->g1();
    if (count == 0) {
        return nullptr;
    }
    jvm::JArray<jint> triggers = jvm::JArray<jint>(count);
    for (jint i = 0; i < count; i++) {
        triggers[i] = buffer->g4();
    }
    return triggers;
}

// client!be.b (III)V
void Component::swapObjs(jint oldIndex, jint newIndex) {
    jint tmpObj = this->objTypes[newIndex];
    this->objTypes[newIndex] = this->objTypes[oldIndex];
    this->objTypes[oldIndex] = tmpObj;
    jint tmpCount = this->objCounts[newIndex];
    this->objCounts[newIndex] = this->objCounts[oldIndex];
    this->objCounts[oldIndex] = tmpCount;
}

// client!be.a (ILclient!tk;IIIZLclient!hh;)Lclient!ak;
jvm::Ref<Model> Component::getModel(jint frame, jvm::Ref<SeqType> seq, jint nextFrame, jint tweenDelta, jboolean active, jvm::Ref<PlayerAppearance> appearance) {
    Component::loadFailed = false;
    jint mType = 0;
    jint mId = 0;
    if (active) {
        mType = this->activeModelType;
        mId = this->activeModelId;
    } else {
        mId = this->modelId;
        mType = this->modelType;
    }
    if (mType == 0) {
        return nullptr;
    } else if (mType == 1 && mId == -1) {
        return nullptr;
    } else {
        jvm::Ref<Model> model;
        if (mType == 1) {
            model = jvm::jcast<Model>(Component::models->get((jlong)((mType << 16) + mId)));
            if (model == nullptr) {
                jvm::Ref<RawModel> rawModel = RawModel::create(InterfaceList::modelProvider, mId);
                if (rawModel == nullptr) {
                    Component::loadFailed = true;
                    return nullptr;
                }
                model = rawModel->createModel(64, 768, -50, -10, -50);
                Component::models->put(model, (jlong)(mId + (mType << 16)));
            }
            if (seq != nullptr) {
                model = seq->animateEntity(model, frame, tweenDelta, nextFrame);
            }
            return model;
        } else if (mType == 2) {
            model = NpcTypeList::get(mId)->getHeadModel(seq, tweenDelta, frame, nextFrame);
            if (model == nullptr) {
                Component::loadFailed = true;
                return nullptr;
            } else {
                return model;
            }
        } else if (mType == 3) {
            if (appearance == nullptr) {
                return nullptr;
            }
            model = appearance->getHeadModel(tweenDelta, seq, nextFrame, frame);
            if (model == nullptr) {
                Component::loadFailed = true;
                return nullptr;
            } else {
                return model;
            }
        } else if (mType == 4) {
            jvm::Ref<ObjType> objType = ObjTypeList::get(mId);
            jvm::Ref<Model> objModel = objType->getModel(frame, tweenDelta, seq, 10, nextFrame);
            if (objModel == nullptr) {
                Component::loadFailed = true;
                return nullptr;
            } else {
                return objModel;
            }
        } else if (mType == 6) {
            model = NpcTypeList::get(mId)->getBodyModel(nullptr, 0, 0, frame, tweenDelta, nextFrame, nullptr, 0, seq);
            if (model == nullptr) {
                Component::loadFailed = true;
                return nullptr;
            } else {
                return model;
            }
        } else if (mType != 7) {
            return nullptr;
        } else if (appearance == nullptr) {
            return nullptr;
        } else {
            jint upper = jvm::iushr(this->modelId, 16);
            jint lower = this->modelId & 0xFFFF;
            jint frameCycle = this->modelFrameCycle;
            jvm::Ref<Model> partialModel = appearance->getPartialHeadModel(frame, frameCycle, upper, tweenDelta, seq, nextFrame, lower);
            if (partialModel == nullptr) {
                Component::loadFailed = true;
                return nullptr;
            } else {
                return partialModel;
            }
        }
    }
}

// client!be.a (BZ)Lclient!qf;
jvm::Ref<Sprite> Component::getSprite(jboolean active) {
    Component::loadFailed = false;
    jint spriteId = 0;
    if (active) {
        spriteId = this->activeSpriteId;
    } else {
        spriteId = this->spriteId;
    }
    if (spriteId == -1) {
        return nullptr;
    }
    jlong hash = ((this->vFlip ? INT64_C(1) : INT64_C(0)) << 38) + ((this->hasAlpha ? INT64_C(1) : INT64_C(0)) << 35) + (jlong)spriteId + ((jlong)this->outlineThickness << 36) + ((this->hFlip ? INT64_C(1) : INT64_C(0)) << 39) + ((jlong)this->shadowColor << 40);
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(Component::sprites->get(hash));
    if (sprite != nullptr) {
        return sprite;
    }
    jvm::Ref<SoftwareSprite> swSprite;
    if (this->hasAlpha) {
        swSprite = SoftwareSprite::loadSoftwareAlphaSprite(InterfaceList::spriteProvider, spriteId);
    } else {
        swSprite = SpriteLoader::loadSoftwareSprite(0, InterfaceList::spriteProvider, spriteId);
    }
    if (swSprite == nullptr) {
        Component::loadFailed = true;
        return nullptr;
    }
    if (this->vFlip) {
        swSprite->flipVertical();
    }
    if (this->hFlip) {
        swSprite->flipHorizontal();
    }
    if (this->outlineThickness > 0) {
        swSprite->pad(this->outlineThickness);
    }
    if (this->outlineThickness >= 1) {
        swSprite->drawOutline(1);
    }
    if (this->outlineThickness >= 2) {
        swSprite->drawOutline(16777215);
    }
    if (this->shadowColor != 0) {
        swSprite->drawShadow(this->shadowColor);
    }
    if (!GlRenderer::enabled) {
        sprite = swSprite;
    } else if (jvm::instanceOf<SoftwareAlphaSprite>(swSprite)) {
        sprite = jvm::jnew<GlAlphaSprite>(swSprite);
    } else {
        sprite = jvm::jnew<GlSprite>(swSprite);
    }
    Component::sprites->put(sprite, hash);
    return sprite;
}

// client!be.c (ILclient!wa;)V
void Component::decodeIf3(jvm::Ref<Buffer> buffer) {
    this->if3 = true;
    buffer->offset++;
    this->type = buffer->g1();
    if ((this->type & 0x80) != 0) {
        this->type &= 0x7F;
        buffer->gjstr();
    }
    this->clientCode = buffer->g2();
    this->baseX = buffer->g2b();
    this->baseY = buffer->g2b();
    this->baseWidth = buffer->g2();
    this->baseHeight = buffer->g2();
    this->dynamicWidthValue = buffer->g1b();
    this->dynamicHeightValue = buffer->g1b();
    this->yMode = buffer->g1b();
    this->xMode = buffer->g1b();
    this->overlayer = buffer->g2();
    if (this->overlayer == 65535) {
        this->overlayer = -1;
    } else {
        this->overlayer = (this->id & -65536) + this->overlayer;
    }
    this->hidden = buffer->g1() == 1;
    if (this->type == 0) {
        this->scrollMaxH = buffer->g2();
        this->scrollMaxV = buffer->g2();
        this->noClickThrough = buffer->g1() == 1;
    }
    jint flags = 0;
    if (this->type == 5) {
        this->spriteId = buffer->g4();
        this->angle2d = buffer->g2();
        flags = buffer->g1();
        this->hasAlpha = (flags & 0x2) != 0;
        this->spriteTiling = (flags & 0x1) != 0;
        this->alpha = buffer->g1();
        this->outlineThickness = buffer->g1();
        this->shadowColor = buffer->g4();
        this->vFlip = buffer->g1() == 1;
        this->hFlip = buffer->g1() == 1;
    }
    if (this->type == 6) {
        this->modelType = 1;
        this->modelId = buffer->g2();
        if (this->modelId == 65535) {
            this->modelId = -1;
        }
        this->modelOriginX = buffer->g2b();
        this->modelOriginY = buffer->g2b();
        this->modelXAngle = buffer->g2();
        this->modelYAngle = buffer->g2();
        this->modelYOffset = buffer->g2();
        this->modelZoom = buffer->g2();
        this->modelSeqId = buffer->g2();
        if (this->modelSeqId == 65535) {
            this->modelSeqId = -1;
        }
        this->modelOrtho = buffer->g1() == 1;
        this->modelViewAngle = (jshort)buffer->g2();
        this->modelNearClip = (jshort)buffer->g2();
        this->modelTransparent = buffer->g1() == 1;
        if (this->dynamicWidthValue != 0) {
            this->modelViewportWidth = buffer->g2();
        }
        if (this->dynamicHeightValue != 0) {
            this->modelViewportHeight = buffer->g2();
        }
    }
    if (this->type == 4) {
        this->font = buffer->g2();
        if (this->font == 65535) {
            this->font = -1;
        }
        this->text = buffer->gjstr();
        this->vpadding = buffer->g1();
        this->halign = buffer->g1();
        this->valign = buffer->g1();
        this->shadowed = buffer->g1() == 1;
        this->color = buffer->g4();
    }
    if (this->type == 3) {
        this->color = buffer->g4();
        this->filled = buffer->g1() == 1;
        this->alpha = buffer->g1();
    }
    if (this->type == 9) {
        this->lineWidth = buffer->g1();
        this->color = buffer->g4();
        this->lineFlipped = buffer->g1() == 1;
    }
    flags = buffer->g3();
    jint keyData = buffer->g1();
    jint opFlags = 0;
    if (keyData != 0) {
        this->keyRepeatDelays = jvm::JArray<jint>(10);
        this->keyCodes = jvm::JArray<jbyte>(10);
        this->keyModifiers = jvm::JArray<jbyte>(10);
        while (keyData != 0) {
            opFlags = (keyData >> 4) - 1;
            keyData = buffer->g1() | (keyData << 8);
            keyData &= 0xFFF;
            if (keyData == 4095) {
                this->keyRepeatDelays[opFlags] = -1;
            } else {
                this->keyRepeatDelays[opFlags] = keyData;
            }
            this->keyCodes[opFlags] = buffer->g1b();
            this->keyModifiers[opFlags] = buffer->g1b();
            keyData = buffer->g1();
        }
    }
    this->optionBase = buffer->gjstr();
    opFlags = buffer->g1();
    jint opCount = opFlags & 0xF;
    jint targetOverride = 0;
    if (opCount > 0) {
        this->ops = jvm::JArray<jvm::Ref<JagString> >(opCount);
        for (targetOverride = 0; targetOverride < opCount; targetOverride++) {
            this->ops[targetOverride] = buffer->gjstr();
        }
    }
    jint dragOpCount = opFlags >> 4;
    if (dragOpCount > 0) {
        targetOverride = buffer->g1();
        this->dragTargets = jvm::JArray<jint>(targetOverride + 1);
        for (jint i = 0; i < this->dragTargets.length(); i++) {
            this->dragTargets[i] = -1;
        }
        this->dragTargets[targetOverride] = buffer->g2();
    }
    if (dragOpCount > 1) {
        targetOverride = buffer->g1();
        this->dragTargets[targetOverride] = buffer->g2();
    }
    this->dragDeadzone = buffer->g1();
    this->dragDeadtime = buffer->g1();
    this->dragRenderBehavior = buffer->g1() == 1;
    targetOverride = -1;
    this->optionCircumfix = buffer->gjstr();
    if (ServerActiveProperties::getTargetMask(flags) != 0) {
        targetOverride = buffer->g2();
        this->targetCursor = buffer->g2();
        if (targetOverride == 65535) {
            targetOverride = -1;
        }
        if (this->targetCursor == 65535) {
            this->targetCursor = -1;
        }
        this->defaultTargetCursor = buffer->g2();
        if (this->defaultTargetCursor == 65535) {
            this->defaultTargetCursor = -1;
        }
    }
    this->properties = jvm::jnew<ServerActiveProperties>(flags, targetOverride);
    this->onLoad = this->decodeEventHandler(buffer);
    this->onMouseOver = this->decodeEventHandler(buffer);
    this->onMouseLeave = this->decodeEventHandler(buffer);
    this->onUseWith = this->decodeEventHandler(buffer);
    this->onUse = this->decodeEventHandler(buffer);
    this->onVarpTransmit = this->decodeEventHandler(buffer);
    this->onInvTransmit = this->decodeEventHandler(buffer);
    this->onStatTransmit = this->decodeEventHandler(buffer);
    this->onTimer = this->decodeEventHandler(buffer);
    this->onOptionClick = this->decodeEventHandler(buffer);
    this->onMouseRepeat = this->decodeEventHandler(buffer);
    this->onClickRepeat = this->decodeEventHandler(buffer);
    this->onDrag = this->decodeEventHandler(buffer);
    this->onRelease = this->decodeEventHandler(buffer);
    this->onHold = this->decodeEventHandler(buffer);
    this->onDragStart = this->decodeEventHandler(buffer);
    this->onDragRelease = this->decodeEventHandler(buffer);
    this->onScroll = this->decodeEventHandler(buffer);
    this->onVarcTransmit = this->decodeEventHandler(buffer);
    this->onVarcstrTransmit = this->decodeEventHandler(buffer);
    this->varpTriggers = this->decodeTriggers(buffer);
    this->inventoryTriggers = this->decodeTriggers(buffer);
    this->statTriggers = this->decodeTriggers(buffer);
    this->varcTriggers = this->decodeTriggers(buffer);
    this->varcstrTriggers = this->decodeTriggers(buffer);
}

// client!be.a ([Lclient!ok;I)Lclient!rk;
jvm::Ref<Font> Component::getFont(jvm::JArray<jvm::Ref<IndexedSprite> > nameIcons) {
    Component::loadFailed = false;
    if (this->font == -1) {
        return nullptr;
    }
    jvm::Ref<Font> cachedFont = jvm::jcast<Font>(Component::fonts->get((jlong)this->font));
    if (cachedFont != nullptr) {
        return cachedFont;
    }
    cachedFont = Font::load(this->font, InterfaceList::spriteProvider, InterfaceList::fontProvider);
    if (cachedFont == nullptr) {
        Component::loadFailed = true;
    } else {
        cachedFont->setNameIcons(nameIcons, nullptr);
        Component::fonts->put(cachedFont, (jlong)this->font);
    }
    return cachedFont;
}

// static initializers, in Java's textual order
void Component::clinit() {
    sprites = jvm::jnew<SoftLruHashTable>(200);
    models = jvm::jnew<SoftLruHashTable>(50);
    fonts = jvm::jnew<SoftLruHashTable>(20);
    EMPTY_STRING = JagString::parse(jvm::String(""));
    DEFAULT_SERVER_ACTIVE_PROPERTIES = jvm::jnew<ServerActiveProperties>(0, -1);
}


} // namespace rt4
