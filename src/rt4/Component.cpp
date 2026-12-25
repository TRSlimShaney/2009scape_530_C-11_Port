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

jvm::Ref<SoftLruHashTable> Component::sprites;
jvm::Ref<SoftLruHashTable> Component::models;
jvm::Ref<SoftLruHashTable> Component::fonts;
bool Component::loadFailed = false;
jvm::Ref<JagString> Component::EMPTY_STRING;
jvm::Ref<ServerActiveProperties> Component::DEFAULT_SERVER_ACTIVE_PROPERTIES;

Component::Component() {
    optionSuffix = EMPTY_STRING;
    properties = DEFAULT_SERVER_ACTIVE_PROPERTIES;
    text = EMPTY_STRING;
    optionBase = EMPTY_STRING;
    optionCircumfix = EMPTY_STRING;
    activeText = EMPTY_STRING;
    option = LocalizedText::OK;
}

Component::~Component() {
}

void Component::clean() {
    sprites->clean(50);
    models->clean(50);
    fonts->clean(50);
}

void Component::clear() {
    sprites->clear();
    models->clear();
    fonts->clear();
}

void Component::removeSoft() {
    sprites->removeSoft();
    models->removeSoft();
    fonts->removeSoft();
}

void Component::setDragTarget(int index, int target) {
    if ((dragTargets == nullptr) || (dragTargets.length() <= index)) {
        jvm::JArray<int> newTargets = jvm::JArray<int>(index + 1);
        if (dragTargets != nullptr) {
            int i = 0;
            for (i = 0; i < dragTargets.length(); i++) {
                newTargets[i] = dragTargets[i];
            }
            for (i = dragTargets.length(); i < index; i++) {
                newTargets[i] = -1;
            }
        }
        dragTargets = newTargets;
    }
    dragTargets[index] = target;
}

bool Component::buildClickMask() {
    if (clickMaskStart != nullptr) {
        return true;
    }
    jvm::Ref<SoftwareIndexedSprite> sprite = SpriteLoader::loadSoftwareIndexedSprite(spriteId, InterfaceList::spriteProvider);
    if (sprite == nullptr) {
        return false;
    }
    sprite->trim();
    clickMaskStart = jvm::JArray<int>(sprite->height);
    clickMaskWidth = jvm::JArray<int>(sprite->height);
    for (int y = 0; y < sprite->height; y++) {
        int startX = 0;
        int endX = sprite->width;
        int x = 0;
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
        clickMaskStart[y] = startX;
        clickMaskWidth[y] = endX - startX;
    }
    return true;
}

void Component::setOp(jvm::Ref<JagString> op, int index) {
    if ((ops == nullptr) || (ops.length() <= index)) {
        jvm::JArray<jvm::Ref<JagString> > newOps = jvm::JArray<jvm::Ref<JagString> >(index + 1);
        if (ops != nullptr) {
            for (int i = 0; i < ops.length(); i++) {
                newOps[i] = ops[i];
            }
        }
        ops = newOps;
    }
    ops[index] = op;
}

void Component::decodeIf1(jvm::Ref<Buffer> buffer) {
    if3 = false;
    type = buffer->g1();
    buttonType = buffer->g1();
    clientCode = buffer->g2();
    baseX = buffer->g2b();
    baseY = buffer->g2b();
    baseWidth = buffer->g2();
    baseHeight = buffer->g2();
    dynamicWidthValue = (int8_t)0;
    dynamicHeightValue = (int8_t)0;
    yMode = (int8_t)0;
    xMode = (int8_t)0;
    alpha = buffer->g1();
    overlayer = buffer->g2();
    if (overlayer == 65535) {
        overlayer = -1;
    } else {
        overlayer += id & -65536;
    }
    hoverOverlayer = buffer->g2();
    if (hoverOverlayer == 65535) {
        hoverOverlayer = -1;
    }
    int numComparisons = buffer->g1();
    int numScripts = 0;
    if (numComparisons > 0) {
        cs1ComparisonOperands = jvm::JArray<int>(numComparisons);
        cs1ComparisonOpcodes = jvm::JArray<int>(numComparisons);
        for (numScripts = 0; numScripts < numComparisons; numScripts++) {
            cs1ComparisonOpcodes[numScripts] = buffer->g1();
            cs1ComparisonOperands[numScripts] = buffer->g2();
        }
    }
    numScripts = buffer->g1();
    int scriptIdx = 0;
    int scriptLen = 0;
    int j = 0;
    if (numScripts > 0) {
        cs1Scripts = jvm::JArray<jvm::JArray<int> >(numScripts);
        for (scriptIdx = 0; scriptIdx < numScripts; scriptIdx++) {
            scriptLen = buffer->g2();
            cs1Scripts[scriptIdx] = jvm::JArray<int>(scriptLen);
            for (j = 0; j < scriptLen; j++) {
                cs1Scripts[scriptIdx][j] = buffer->g2();
                if (cs1Scripts[scriptIdx][j] == 65535) {
                    cs1Scripts[scriptIdx][j] = -1;
                }
            }
        }
    }
    if (type == 0) {
        scrollMaxV = buffer->g2();
        hidden = buffer->g1() == 1;
    }
    if (type == 1) {
        buffer->g2();
        buffer->g1();
    }
    scriptIdx = 0;
    if (type == 2) {
        dynamicHeightValue = (int8_t)3;
        objCounts = jvm::JArray<int>(baseWidth * baseHeight);
        objTypes = jvm::JArray<int>(baseHeight * baseWidth);
        dynamicWidthValue = (int8_t)3;
        scriptLen = buffer->g1();
        j = buffer->g1();
        if (scriptLen == 1) {
            scriptIdx = 268435456;
        }
        int usable = buffer->g1();
        if (j == 1) {
            scriptIdx |= 0x40000000;
        }
        if (usable == 1) {
            scriptIdx |= INT32_MIN;
        }
        int usableOnSelf = buffer->g1();
        if (usableOnSelf == 1) {
            scriptIdx |= 0x20000000;
        }
        invMarginX = buffer->g1();
        invMarginY = buffer->g1();
        invOffsetY = jvm::JArray<int>(20);
        invOffsetX = jvm::JArray<int>(20);
        invSprite = jvm::JArray<int>(20);
        int i = 0;
        for (i = 0; i < 20; i++) {
            int hasSprite = buffer->g1();
            if (hasSprite == 1) {
                invOffsetX[i] = buffer->g2b();
                invOffsetY[i] = buffer->g2b();
                invSprite[i] = buffer->g4();
            } else {
                invSprite[i] = -1;
            }
        }
        invOptions = jvm::JArray<jvm::Ref<JagString> >(5);
        for (i = 0; i < 5; i++) {
            jvm::Ref<JagString> invOption = buffer->gjstr();
            if (invOption->length() > 0) {
                invOptions[i] = invOption;
                scriptIdx |= jvm::ishl(0x1, (i + 23));
            }
        }
    }
    if (type == 3) {
        filled = buffer->g1() == 1;
    }
    if ((type == 4) || (type == 1)) {
        halign = buffer->g1();
        valign = buffer->g1();
        vpadding = buffer->g1();
        font = buffer->g2();
        if (font == 65535) {
            font = -1;
        }
        shadowed = buffer->g1() == 1;
    }
    if (type == 4) {
        text = buffer->gjstr();
        activeText = buffer->gjstr();
    }
    if ((type == 1) || (type == 3) || (type == 4)) {
        color = buffer->g4();
    }
    if ((type == 3) || (type == 4)) {
        activeColor = buffer->g4();
        overColor = buffer->g4();
        activeOverColor = buffer->g4();
    }
    if (type == 5) {
        spriteId = buffer->g4();
        activeSpriteId = buffer->g4();
    }
    if (type == 6) {
        modelType = 1;
        modelId = buffer->g2();
        if (modelId == 65535) {
            modelId = -1;
        }
        activeModelType = 1;
        activeModelId = buffer->g2();
        if (activeModelId == 65535) {
            activeModelId = -1;
        }
        modelSeqId = buffer->g2();
        if (modelSeqId == 65535) {
            modelSeqId = -1;
        }
        activeModelSeqId = buffer->g2();
        if (activeModelSeqId == 65535) {
            activeModelSeqId = -1;
        }
        modelZoom = buffer->g2();
        modelXAngle = buffer->g2();
        modelYAngle = buffer->g2();
    }
    if (type == 7) {
        dynamicHeightValue = (int8_t)3;
        dynamicWidthValue = (int8_t)3;
        objCounts = jvm::JArray<int>(baseHeight * baseWidth);
        objTypes = jvm::JArray<int>(baseWidth * baseHeight);
        halign = buffer->g1();
        font = buffer->g2();
        if (font == 65535) {
            font = -1;
        }
        shadowed = buffer->g1() == 1;
        color = buffer->g4();
        invMarginX = buffer->g2b();
        invMarginY = buffer->g2b();
        int invHasOptions = buffer->g1();
        if (invHasOptions == 1) {
            scriptIdx |= 0x40000000;
        }
        invOptions = jvm::JArray<jvm::Ref<JagString> >(5);
        for (int i = 0; i < 5; i++) {
            jvm::Ref<JagString> invOption = buffer->gjstr();
            if (invOption->length() > 0) {
                invOptions[i] = invOption;
                scriptIdx |= jvm::ishl(0x1, (i + 23));
            }
        }
    }
    if (type == 8) {
        text = buffer->gjstr();
    }
    if ((buttonType == 2) || (type == 2)) {
        optionCircumfix = buffer->gjstr();
        optionSuffix = buffer->gjstr();
        scriptLen = buffer->g2() & 0x3F;
        scriptIdx |= scriptLen << 11;
    }
    if ((buttonType == 1) || (buttonType == 4) || (buttonType == 5) || (buttonType == 6)) {
        option = buffer->gjstr();
        if (option->length() == 0) {
            if (buttonType == 1) {
                option = LocalizedText::OK;
            }
            if (buttonType == 4) {
                option = LocalizedText::SELECT;
            }
            if (buttonType == 5) {
                option = LocalizedText::SELECT;
            }
            if (buttonType == 6) {
                option = LocalizedText::CONTINUE;
            }
        }
    }
    if ((buttonType == 1) || (buttonType == 4) || (buttonType == 5)) {
        scriptIdx |= 0x400000;
    }
    if (buttonType == 6) {
        scriptIdx |= 0x1;
    }
    properties = jvm::jnew<ServerActiveProperties>(scriptIdx, -1);
}

jvm::Ref<Sprite> Component::getInvSprite(int index) {
    loadFailed = false;
    if ((index < 0) || (index >= invSprite.length())) {
        return nullptr;
    }
    int spriteId = invSprite[index];
    if (spriteId == -1) {
        return nullptr;
    }
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(sprites->get((int64_t)spriteId));
    if (sprite != nullptr) {
        return sprite;
    }
    sprite = SpriteLoader::loadSprites(spriteId, InterfaceList::spriteProvider);
    if (sprite == nullptr) {
        loadFailed = true;
    } else {
        sprites->put(sprite, (int64_t)spriteId);
    }
    return sprite;
}

jvm::JArray<jvm::Ref<jvm::JObject> > Component::decodeEventHandler(jvm::Ref<Buffer> buffer) {
    int count = buffer->g1();
    if (count == 0) {
        return nullptr;
    }
    jvm::JArray<jvm::Ref<jvm::JObject> > result = jvm::JArray<jvm::Ref<jvm::JObject> >(count);
    for (int i = 0; i < count; i++) {
        int valueType = buffer->g1();
        if (valueType == 0) {
            result[i] = jvm::boxInt(buffer->g4());
        } else if (valueType == 1) {
            result[i] = buffer->gjstr();
        }
    }
    hasEventHandlers = true;
    return result;
}

jvm::JArray<int> Component::decodeTriggers(jvm::Ref<Buffer> buffer) {
    int count = buffer->g1();
    if (count == 0) {
        return nullptr;
    }
    jvm::JArray<int> triggers = jvm::JArray<int>(count);
    for (int i = 0; i < count; i++) {
        triggers[i] = buffer->g4();
    }
    return triggers;
}

void Component::swapObjs(int oldIndex, int newIndex) {
    int tmpObj = objTypes[newIndex];
    objTypes[newIndex] = objTypes[oldIndex];
    objTypes[oldIndex] = tmpObj;
    int tmpCount = objCounts[newIndex];
    objCounts[newIndex] = objCounts[oldIndex];
    objCounts[oldIndex] = tmpCount;
}

jvm::Ref<Model> Component::getModel(int frame, jvm::Ref<SeqType> seq, int nextFrame, int tweenDelta, bool active, jvm::Ref<PlayerAppearance> appearance) {
    loadFailed = false;
    int mType = 0;
    int mId = 0;
    if (active) {
        mType = activeModelType;
        mId = activeModelId;
    } else {
        mId = modelId;
        mType = modelType;
    }
    if (mType == 0) {
        return nullptr;
    } else if (mType == 1 && mId == -1) {
        return nullptr;
    } else {
        jvm::Ref<Model> model;
        if (mType == 1) {
            model = jvm::jcast<Model>(models->get((int64_t)((mType << 16) + mId)));
            if (model == nullptr) {
                jvm::Ref<RawModel> rawModel = RawModel::create(InterfaceList::modelProvider, mId);
                if (rawModel == nullptr) {
                    loadFailed = true;
                    return nullptr;
                }
                model = rawModel->createModel(64, 768, -50, -10, -50);
                models->put(model, (int64_t)(mId + (mType << 16)));
            }
            if (seq != nullptr) {
                model = seq->animateEntity(model, frame, tweenDelta, nextFrame);
            }
            return model;
        } else if (mType == 2) {
            model = NpcTypeList::get(mId)->getHeadModel(seq, tweenDelta, frame, nextFrame);
            if (model == nullptr) {
                loadFailed = true;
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
                loadFailed = true;
                return nullptr;
            } else {
                return model;
            }
        } else if (mType == 4) {
            jvm::Ref<ObjType> objType = ObjTypeList::get(mId);
            jvm::Ref<Model> objModel = objType->getModel(frame, tweenDelta, seq, 10, nextFrame);
            if (objModel == nullptr) {
                loadFailed = true;
                return nullptr;
            } else {
                return objModel;
            }
        } else if (mType == 6) {
            model = NpcTypeList::get(mId)->getBodyModel(nullptr, 0, 0, frame, tweenDelta, nextFrame, nullptr, 0, seq);
            if (model == nullptr) {
                loadFailed = true;
                return nullptr;
            } else {
                return model;
            }
        } else if (mType != 7) {
            return nullptr;
        } else if (appearance == nullptr) {
            return nullptr;
        } else {
            int upper = jvm::iushr(modelId, 16);
            int lower = modelId & 0xFFFF;
            int frameCycle = modelFrameCycle;
            jvm::Ref<Model> partialModel = appearance->getPartialHeadModel(frame, frameCycle, upper, tweenDelta, seq, nextFrame, lower);
            if (partialModel == nullptr) {
                loadFailed = true;
                return nullptr;
            } else {
                return partialModel;
            }
        }
    }
}

jvm::Ref<Sprite> Component::getSprite(bool active) {
    loadFailed = false;
    int spriteId = 0;
    if (active) {
        spriteId = activeSpriteId;
    } else {
        spriteId = this->spriteId;
    }
    if (spriteId == -1) {
        return nullptr;
    }
    int64_t hash = ((vFlip ? INT64_C(1) : INT64_C(0)) << 38) + ((hasAlpha ? INT64_C(1) : INT64_C(0)) << 35) + (int64_t)spriteId + ((int64_t)outlineThickness << 36) + ((hFlip ? INT64_C(1) : INT64_C(0)) << 39) + ((int64_t)shadowColor << 40);
    jvm::Ref<Sprite> sprite = jvm::jcast<Sprite>(sprites->get(hash));
    if (sprite != nullptr) {
        return sprite;
    }
    jvm::Ref<SoftwareSprite> swSprite;
    if (hasAlpha) {
        swSprite = SoftwareSprite::loadSoftwareAlphaSprite(InterfaceList::spriteProvider, spriteId);
    } else {
        swSprite = SpriteLoader::loadSoftwareSprite(0, InterfaceList::spriteProvider, spriteId);
    }
    if (swSprite == nullptr) {
        loadFailed = true;
        return nullptr;
    }
    if (vFlip) {
        swSprite->flipVertical();
    }
    if (hFlip) {
        swSprite->flipHorizontal();
    }
    if (outlineThickness > 0) {
        swSprite->pad(outlineThickness);
    }
    if (outlineThickness >= 1) {
        swSprite->drawOutline(1);
    }
    if (outlineThickness >= 2) {
        swSprite->drawOutline(16777215);
    }
    if (shadowColor != 0) {
        swSprite->drawShadow(shadowColor);
    }
    if (!GlRenderer::enabled) {
        sprite = swSprite;
    } else if (jvm::instanceOf<SoftwareAlphaSprite>(swSprite)) {
        sprite = jvm::jnew<GlAlphaSprite>(swSprite);
    } else {
        sprite = jvm::jnew<GlSprite>(swSprite);
    }
    sprites->put(sprite, hash);
    return sprite;
}

void Component::decodeIf3(jvm::Ref<Buffer> buffer) {
    if3 = true;
    buffer->offset++;
    type = buffer->g1();
    if ((type & 0x80) != 0) {
        type &= 0x7F;
        buffer->gjstr();
    }
    clientCode = buffer->g2();
    baseX = buffer->g2b();
    baseY = buffer->g2b();
    baseWidth = buffer->g2();
    baseHeight = buffer->g2();
    dynamicWidthValue = buffer->g1b();
    dynamicHeightValue = buffer->g1b();
    yMode = buffer->g1b();
    xMode = buffer->g1b();
    overlayer = buffer->g2();
    if (overlayer == 65535) {
        overlayer = -1;
    } else {
        overlayer = (id & -65536) + overlayer;
    }
    hidden = buffer->g1() == 1;
    if (type == 0) {
        scrollMaxH = buffer->g2();
        scrollMaxV = buffer->g2();
        noClickThrough = buffer->g1() == 1;
    }
    int flags = 0;
    if (type == 5) {
        spriteId = buffer->g4();
        angle2d = buffer->g2();
        flags = buffer->g1();
        hasAlpha = (flags & 0x2) != 0;
        spriteTiling = (flags & 0x1) != 0;
        alpha = buffer->g1();
        outlineThickness = buffer->g1();
        shadowColor = buffer->g4();
        vFlip = buffer->g1() == 1;
        hFlip = buffer->g1() == 1;
    }
    if (type == 6) {
        modelType = 1;
        modelId = buffer->g2();
        if (modelId == 65535) {
            modelId = -1;
        }
        modelOriginX = buffer->g2b();
        modelOriginY = buffer->g2b();
        modelXAngle = buffer->g2();
        modelYAngle = buffer->g2();
        modelYOffset = buffer->g2();
        modelZoom = buffer->g2();
        modelSeqId = buffer->g2();
        if (modelSeqId == 65535) {
            modelSeqId = -1;
        }
        modelOrtho = buffer->g1() == 1;
        modelViewAngle = (int16_t)buffer->g2();
        modelNearClip = (int16_t)buffer->g2();
        modelTransparent = buffer->g1() == 1;
        if (dynamicWidthValue != 0) {
            modelViewportWidth = buffer->g2();
        }
        if (dynamicHeightValue != 0) {
            modelViewportHeight = buffer->g2();
        }
    }
    if (type == 4) {
        font = buffer->g2();
        if (font == 65535) {
            font = -1;
        }
        text = buffer->gjstr();
        vpadding = buffer->g1();
        halign = buffer->g1();
        valign = buffer->g1();
        shadowed = buffer->g1() == 1;
        color = buffer->g4();
    }
    if (type == 3) {
        color = buffer->g4();
        filled = buffer->g1() == 1;
        alpha = buffer->g1();
    }
    if (type == 9) {
        lineWidth = buffer->g1();
        color = buffer->g4();
        lineFlipped = buffer->g1() == 1;
    }
    flags = buffer->g3();
    int keyData = buffer->g1();
    int opFlags = 0;
    if (keyData != 0) {
        keyRepeatDelays = jvm::JArray<int>(10);
        keyCodes = jvm::JArray<int8_t>(10);
        keyModifiers = jvm::JArray<int8_t>(10);
        while (keyData != 0) {
            opFlags = (keyData >> 4) - 1;
            keyData = buffer->g1() | (keyData << 8);
            keyData &= 0xFFF;
            if (keyData == 4095) {
                keyRepeatDelays[opFlags] = -1;
            } else {
                keyRepeatDelays[opFlags] = keyData;
            }
            keyCodes[opFlags] = buffer->g1b();
            keyModifiers[opFlags] = buffer->g1b();
            keyData = buffer->g1();
        }
    }
    optionBase = buffer->gjstr();
    opFlags = buffer->g1();
    int opCount = opFlags & 0xF;
    int targetOverride = 0;
    if (opCount > 0) {
        ops = jvm::JArray<jvm::Ref<JagString> >(opCount);
        for (targetOverride = 0; targetOverride < opCount; targetOverride++) {
            ops[targetOverride] = buffer->gjstr();
        }
    }
    int dragOpCount = opFlags >> 4;
    if (dragOpCount > 0) {
        targetOverride = buffer->g1();
        dragTargets = jvm::JArray<int>(targetOverride + 1);
        for (int i = 0; i < dragTargets.length(); i++) {
            dragTargets[i] = -1;
        }
        dragTargets[targetOverride] = buffer->g2();
    }
    if (dragOpCount > 1) {
        targetOverride = buffer->g1();
        dragTargets[targetOverride] = buffer->g2();
    }
    dragDeadzone = buffer->g1();
    dragDeadtime = buffer->g1();
    dragRenderBehavior = buffer->g1() == 1;
    targetOverride = -1;
    optionCircumfix = buffer->gjstr();
    if (ServerActiveProperties::getTargetMask(flags) != 0) {
        targetOverride = buffer->g2();
        targetCursor = buffer->g2();
        if (targetOverride == 65535) {
            targetOverride = -1;
        }
        if (targetCursor == 65535) {
            targetCursor = -1;
        }
        defaultTargetCursor = buffer->g2();
        if (defaultTargetCursor == 65535) {
            defaultTargetCursor = -1;
        }
    }
    properties = jvm::jnew<ServerActiveProperties>(flags, targetOverride);
    onLoad = decodeEventHandler(buffer);
    onMouseOver = decodeEventHandler(buffer);
    onMouseLeave = decodeEventHandler(buffer);
    onUseWith = decodeEventHandler(buffer);
    onUse = decodeEventHandler(buffer);
    onVarpTransmit = decodeEventHandler(buffer);
    onInvTransmit = decodeEventHandler(buffer);
    onStatTransmit = decodeEventHandler(buffer);
    onTimer = decodeEventHandler(buffer);
    onOptionClick = decodeEventHandler(buffer);
    onMouseRepeat = decodeEventHandler(buffer);
    onClickRepeat = decodeEventHandler(buffer);
    onDrag = decodeEventHandler(buffer);
    onRelease = decodeEventHandler(buffer);
    onHold = decodeEventHandler(buffer);
    onDragStart = decodeEventHandler(buffer);
    onDragRelease = decodeEventHandler(buffer);
    onScroll = decodeEventHandler(buffer);
    onVarcTransmit = decodeEventHandler(buffer);
    onVarcstrTransmit = decodeEventHandler(buffer);
    varpTriggers = decodeTriggers(buffer);
    inventoryTriggers = decodeTriggers(buffer);
    statTriggers = decodeTriggers(buffer);
    varcTriggers = decodeTriggers(buffer);
    varcstrTriggers = decodeTriggers(buffer);
}

jvm::Ref<Font> Component::getFont(jvm::JArray<jvm::Ref<IndexedSprite> > nameIcons) {
    loadFailed = false;
    if (font == -1) {
        return nullptr;
    }
    jvm::Ref<Font> cachedFont = jvm::jcast<Font>(fonts->get((int64_t)font));
    if (cachedFont != nullptr) {
        return cachedFont;
    }
    cachedFont = Font::load(font, InterfaceList::spriteProvider, InterfaceList::fontProvider);
    if (cachedFont == nullptr) {
        loadFailed = true;
    } else {
        cachedFont->setNameIcons(nameIcons, nullptr);
        fonts->put(cachedFont, (int64_t)font);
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
