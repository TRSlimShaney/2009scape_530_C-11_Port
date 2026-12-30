#include "ui/Component.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>

#include "cache/Js5.h"
#include "config/NpcType.h"
#include "config/NpcTypeList.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/SeqType.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "core/LocalizedText.h"
#include "graphics/Font.h"
#include "graphics/GlRenderer.h"
#include "graphics/IndexedSprite.h"
#include "graphics/Model.h"
#include "graphics/RawModel.h"
#include "graphics/SoftwareIndexedSprite.h"
#include "graphics/SoftwareSprite.h"
#include "graphics/Sprite.h"
#include "graphics/SpriteFile.h"
#include "ui/InterfaceList.h"
#include "world/PlayerAppearance.h"
#include "ui/ComponentAssets.h"

namespace rt4 {

namespace {

const int PLACED_SLOTS = 20;  // may be moved from the grid

template <typename T>
void makeRoom(UniqueArray<T>& array, int index, const T& filler) {
    if (!array.empty() && index < array.length()) return;
    UniqueArray<T> longer(index + 1);
    const int before = array.empty() ? 0 : array.length();
    for (int i = 0; i <= index; i++) longer.at(i) = i < before ? array.at(i) : filler;
    array = std::move(longer);
}

bool readFlag(Buffer& in) { return in.g1() == 1; }

int readIdOrNone(Buffer& in) {
    const int id = in.g2();
    return id == 0xFFFF ? -1 : id;
}

UniqueArray<int> readTriggers(Buffer& in) {
    const int count = in.g1();
    if (count == 0) return {};
    UniqueArray<int> triggers(count);
    for (int& trigger : triggers) trigger = in.g4();
    return triggers;
}

// These bits of the server's properties are given by single flags in an older component.
struct Allowed {
    int bits = 0;

    void add(int bit, bool isSet) { bits |= isSet ? shl(1, bit) : 0; }

    UniqueArray<Text> readOptions(Buffer& in) {
        UniqueArray<Text> options(5);
        for (int i = 0; i < 5; i++) {
            const Text option = in.gjstr();
            if (option.length() == 0) continue;
            options.at(i) = option;
            add(23 + i, true);
        }
        return options;
    }
};

} // namespace


Component::Component() : text(""), activeText(""), option(LocalizedText::of(Phrase::OK)), optionBase(""), useVerb(""), useName("") {}

// ---- From the cache ----------------------------------------------------------------------------

void Component::decodeOlder(Buffer& in) {
    enum { SWAP_ITEMS = 28, REPLACE_ITEMS = 29, USE_ITEM_OPTIONS = 30, USE_ITEMS = 31 };
    enum Button { PLAIN = 1, SELECTABLE = 2, TOGGLE = 4, SET_VALUE = 5, CONTINUE = 6 };
    enum { OF_CELLS = 3 };
    Allowed allowed;
    isNewer = false;
    type = in.g1();
    buttonType = in.g1();
    clientCode = in.g2();
    baseX = in.g2b();
    baseY = in.g2b();
    baseWidth = in.g2();
    baseHeight = in.g2();
    alpha = in.g1();
    layer = readIdOrNone(in);
    if (layer != -1) layer += id & ~0xFFFF;
    hoverLayer = readIdOrNone(in);
    const int comparisonCount = in.g1();
    if (comparisonCount > 0) {
        comparisons = UniqueArray<int>(comparisonCount);
        comparedWith = UniqueArray<int>(comparisonCount);
        for (int i = 0; i < comparisonCount; i++) {
            comparisons.at(i) = in.g1();
            comparedWith.at(i) = in.g2();
        }
    }
    const int scriptCount = in.g1();
    if (scriptCount > 0) {
        valueScripts = UniqueArray<UniqueArray<int>>(scriptCount);
        for (UniqueArray<int>& script : valueScripts) {
            script = UniqueArray<int>(in.g2());
            for (int& code : script) code = readIdOrNone(in);
        }
    }
    if (type == LAYER) {
        contentHeight = in.g2();
        hidden = readFlag(in);
    }
    if (type == UNUSED) {
        in.g2();
        in.g1();
    }
    if (type == INVENTORY) {
        widthMode = heightMode = OF_CELLS;
        objCounts = UniqueArray<int>(baseWidth * baseHeight);
        objTypes = UniqueArray<int>(baseWidth * baseHeight);
        allowed.add(SWAP_ITEMS, readFlag(in));
        allowed.add(USE_ITEM_OPTIONS, readFlag(in));
        allowed.add(USE_ITEMS, readFlag(in));
        allowed.add(REPLACE_ITEMS, readFlag(in));
        invMarginX = in.g1();
        invMarginY = in.g1();
        invOffsetX = UniqueArray<int>(PLACED_SLOTS);
        invOffsetY = UniqueArray<int>(PLACED_SLOTS);
        invSprite = UniqueArray<int>(PLACED_SLOTS);
        for (int i = 0; i < PLACED_SLOTS; i++) {
            invSprite.at(i) = -1;
            if (!readFlag(in)) continue;
            invOffsetX.at(i) = in.g2b();
            invOffsetY.at(i) = in.g2b();
            invSprite.at(i) = in.g4();
        }
        invOptions = allowed.readOptions(in);
    }
    if (type == RECTANGLE) filled = readFlag(in);
    if (type == TEXT || type == UNUSED) {
        halign = in.g1();
        valign = in.g1();
        vpadding = in.g1();
        font = readIdOrNone(in);
        shadowed = readFlag(in);
    }
    if (type == TEXT) {
        text = in.gjstr();
        activeText = in.gjstr();
    }
    if (type == UNUSED || type == RECTANGLE || type == TEXT) color = in.g4();
    if (type == RECTANGLE || type == TEXT) {
        activeColor = in.g4();
        overColor = in.g4();
        activeOverColor = in.g4();
    }
    if (type == SPRITE) {
        spriteId = in.g4();
        activeSpriteId = in.g4();
    }
    if (type == MODEL) {
        modelId = readIdOrNone(in);
        activeModelId = readIdOrNone(in);
        modelSeqId = readIdOrNone(in);
        activeModelSeqId = readIdOrNone(in);
        modelZoom = in.g2();
        modelXAngle = in.g2();
        modelYAngle = in.g2();
    }
    if (type == INVENTORY_AS_TEXT) {
        widthMode = heightMode = OF_CELLS;
        objCounts = UniqueArray<int>(baseWidth * baseHeight);
        objTypes = UniqueArray<int>(baseWidth * baseHeight);
        halign = in.g1();
        font = readIdOrNone(in);
        shadowed = readFlag(in);
        color = in.g4();
        invMarginX = in.g2b();
        invMarginY = in.g2b();
        allowed.add(USE_ITEM_OPTIONS, readFlag(in));
        invOptions = allowed.readOptions(in);
    }
    if (type == TOOLTIP) text = in.gjstr();
    if (buttonType == SELECTABLE || type == INVENTORY) {
        useVerb = in.gjstr();
        useName = in.gjstr();
        allowed.bits |= (in.g2() & 0x3F) << 11;  // what it can be used on
    }
    if (buttonType == PLAIN || buttonType == TOGGLE || buttonType == SET_VALUE || buttonType == CONTINUE) {
        option = in.gjstr();
        if (option.length() == 0) option = buttonType == PLAIN ? LocalizedText::of(Phrase::OK) : buttonType == CONTINUE ? LocalizedText::of(Phrase::CONTINUE) : LocalizedText::of(Phrase::SELECT);
        allowed.add(buttonType == CONTINUE ? 0 : 22, true);
    }
    properties = ServerActiveProperties(allowed.bits, -1);
}

void Component::decodeNewer(Buffer& in) {
    isNewer = true;
    in.offset++;
    type = in.g1();
    if ((type & 0x80) != 0) {
        type &= 0x7F;
        in.gjstr();  // its name
    }
    clientCode = in.g2();
    baseX = in.g2b();
    baseY = in.g2b();
    baseWidth = in.g2();
    baseHeight = in.g2();
    widthMode = in.g1b();
    heightMode = in.g1b();
    xMode = in.g1b();
    yMode = in.g1b();
    layer = readIdOrNone(in);
    if (layer != -1) layer += id & ~0xFFFF;
    hidden = readFlag(in);
    if (type == LAYER) {
        contentWidth = in.g2();
        contentHeight = in.g2();
        blocksMouse = readFlag(in);
    }
    if (type == SPRITE) {
        spriteId = in.g4();
        angle2d = in.g2();
        const int flags = in.g1();
        isTiled = (flags & 1) != 0;
        hasAlpha = (flags & 2) != 0;
        alpha = in.g1();
        outlineThickness = in.g1();
        shadowColor = in.g4();
        vFlip = readFlag(in);
        hFlip = readFlag(in);
    }
    if (type == MODEL) {
        modelId = readIdOrNone(in);
        modelOriginX = in.g2b();
        modelOriginY = in.g2b();
        modelXAngle = in.g2();
        modelYAngle = in.g2();
        modelYOffset = in.g2();
        modelZoom = in.g2();
        modelSeqId = readIdOrNone(in);
        modelOrtho = readFlag(in);
        modelViewAngle = (int16_t)in.g2();
        modelNearClip = (int16_t)in.g2();
        modelTransparent = readFlag(in);
        if (widthMode != 0) modelViewportWidth = in.g2();
        if (heightMode != 0) modelViewportHeight = in.g2();
    }
    if (type == TEXT) {
        font = readIdOrNone(in);
        text = in.gjstr();
        vpadding = in.g1();
        halign = in.g1();
        valign = in.g1();
        shadowed = readFlag(in);
        color = in.g4();
    }
    if (type == RECTANGLE) {
        color = in.g4();
        filled = readFlag(in);
        alpha = in.g1();
    }
    if (type == LINE) {
        lineWidth = in.g1();
        color = in.g4();
        lineFlipped = readFlag(in);
    }
    const int allowed = in.g3();

    // The keys: the upper half of the first byte is which option, from 1; the lower one belongs to the delay
    while (const int first = in.g1()) {
        const int MOST = 10, NEVER = 0xFFF;
        if (keyCodes == nullptr) {
            keyRepeatDelays = UniqueArray<int>(MOST);
            keyCodes = Array<int8_t>(MOST);
            keyModifiers = Array<int8_t>(MOST);
        }
        const int key = (first >> 4) - 1, delay = (first & 0xF) << 8 | in.g1();
        keyRepeatDelays.at(key) = delay == NEVER ? -1 : delay;
        keyCodes.at(key) = in.g1b();
        keyModifiers.at(key) = in.g1b();
    }
    optionBase = in.gjstr();
    const int counts = in.g1(), opCount = counts & 0xF, cursorCount = counts >> 4;
    if (opCount > 0) {
        ops = UniqueArray<Text>(opCount);
        for (Text& op : ops) op = in.gjstr();
    }
    // There are two of these at most, and there is only room up to the first.
    for (int i = 0; i < std::min(cursorCount, 2); i++) {
        const int index = in.g1();
        if (i == 0) makeRoom(opCursors, index, -1);
        opCursors.at(index) = in.g2();
    }
    dragDeadzone = in.g1();
    dragDeadtime = in.g1();
    dragRenderBehavior = readFlag(in);
    useVerb = in.gjstr();
    int targetParam = -1;
    if (ServerActiveProperties(allowed, -1).getTargetMask() != 0) {
        targetParam = readIdOrNone(in);
        targetCursor = readIdOrNone(in);
        defaultTargetCursor = readIdOrNone(in);
    }
    properties = ServerActiveProperties(allowed, targetParam);
    for (ScriptCall* const script : {&onLoad, &onMouseOver, &onMouseLeave, &onUseWith, &onUse, &onVarpTransmit, &onInvTransmit, &onStatTransmit, &onTimer,
             &onOptionClick, &onMouseRepeat, &onClickRepeat, &onDrag, &onRelease, &onHold, &onDragStart, &onDragRelease, &onScroll, &onVarcTransmit, &onVarcstrTransmit}) {
        *script = decodeScript(in);
    }
    for (UniqueArray<int>* const triggers : {&varpTriggers, &inventoryTriggers, &statTriggers, &varcTriggers, &varcstrTriggers}) *triggers = readTriggers(in);
}

ScriptCall Component::decodeScript(Buffer& in) {
    enum { NUMBER, TEXT_VALUE };
    const int count = in.g1();
    if (count == 0) return nullptr;
    ScriptCall call(count);
    for (ScriptValue& value : call) {
        const int kind = in.g1();
        if (kind == NUMBER) value = in.g4();
        else if (kind == TEXT_VALUE) value = in.gjstr();
    }
    hasScripts = true;
    return call;
}

// ---- Changes -----------------------------------------------------------------------------------

void Component::setOp(const Text& op, int index) {
    makeRoom(ops, index, Text());
    ops.at(index) = op;
}

void Component::setOpCursor(int index, int cursor) {
    makeRoom(opCursors, index, opCursors.empty() ? 0 : -1);
    opCursors.at(index) = cursor;
}

Component::Point Component::slotPosition(int slot) const {
    const int SIZE = 32;
    Point corner{slot % baseWidth * (invMarginX + SIZE), slot / baseWidth * (invMarginY + SIZE)};
    if (slot < PLACED_SLOTS) {
        corner.x += invOffsetX.at(slot);
        corner.y += invOffsetY.at(slot);
    }
    return corner;
}

void Component::swapObjs(int slot, int other) {
    std::swap(objTypes.at(slot), objTypes.at(other));
    std::swap(objCounts.at(slot), objCounts.at(other));
}

// Of each line, only the first stretch counts.
bool Component::buildClickMask(Client& client) {
    if (!clickMaskStart.empty()) return true;
    const Ref<SoftwareIndexedSprite> sprite = SpriteFile(client.interfaces.spriteProvider, spriteId).softwareIndexedSprite();
    if (sprite == nullptr) return false;
    sprite->fillBox();
    clickMaskStart = UniqueArray<int>(sprite->height);
    clickMaskWidth = UniqueArray<int>(sprite->height);
    const auto isEmpty = [](int8_t pixel) { return pixel == 0; };
    for (int y = 0; y < sprite->height; y++) {
        const int8_t* const line = sprite->pixels.begin() + y * sprite->width;
        const int8_t* const end = line + sprite->width;
        const int8_t* start = std::find_if_not(line, end, isEmpty);
        if (start == end) start = line;  // an empty line
        clickMaskStart.at(y) = (int)(start - line);
        clickMaskWidth.at(y) = (int)(std::find_if(start, end, isEmpty) - start);
    }
    return true;
}

// ---- What it shows -----------------------------------------------------------------------------

Ref<Sprite> Component::getInvSprite(Client& client, int slot) const {
    client.componentAssets.loadFailed = false;
    const int sprite = slot >= 0 && slot < invSprite.length() ? invSprite.at(slot) : -1;
    if (sprite == -1) return nullptr;
    Ref<Sprite> found = client.componentAssets.sprites.get(sprite);
    if (found != nullptr) return found;
    found = SpriteFile(client.interfaces.spriteProvider, sprite).sprite(client);
    client.componentAssets.loadFailed = found == nullptr;
    if (!client.componentAssets.loadFailed) client.componentAssets.sprites.put(found, sprite);
    return found;
}

Ref<Sprite> Component::getSprite(Client& client, bool active) const {
    client.componentAssets.loadFailed = false;
    const int sprite = active ? activeSpriteId : spriteId;
    if (sprite == -1) return nullptr;
    const int64_t key = (int64_t)sprite + ((int64_t)hasAlpha << 35) + ((int64_t)outlineThickness << 36) + ((int64_t)vFlip << 38) + ((int64_t)hFlip << 39) + ((int64_t)shadowColor << 40);
    const Ref<Sprite> known = client.componentAssets.sprites.get(key);
    if (known != nullptr) return known;
    const SpriteFile file(client.interfaces.spriteProvider, sprite);
    const Ref<SoftwareSprite> made = hasAlpha ? file.softwareAlphaSprite() : file.softwareSprite();
    client.componentAssets.loadFailed = made == nullptr;
    if (client.componentAssets.loadFailed) return nullptr;
    if (vFlip) made->flipVertical();
    if (hFlip) made->flipHorizontal();
    if (outlineThickness > 0) made->pad(outlineThickness);
    if (outlineThickness >= 1) made->drawOutline(1);
    if (outlineThickness >= 2) made->drawOutline(0xFFFFFF);
    if (shadowColor != 0) made->drawShadow(shadowColor);
    const Ref<Sprite> found = client.gl.enabled ? Sprite::forRenderer(client, made) : made->withPalette();
    client.componentAssets.sprites.put(found, key);
    return found;
}

Ref<Font> Component::getFont(Client& client, ArrayView<const Ref<IndexedSprite>> nameIcons) const {
    client.componentAssets.loadFailed = false;
    if (font == -1) return nullptr;
    Ref<Font> found = client.componentAssets.fonts.get(font);
    if (found != nullptr) return found;
    found = Font::load(client, font, client.interfaces.spriteProvider, client.interfaces.fontProvider);
    client.componentAssets.loadFailed = found == nullptr;
    if (client.componentAssets.loadFailed) return nullptr;
    found->setNameIcons(nameIcons);
    client.componentAssets.fonts.put(found, font);
    return found;
}

namespace {

Ref<Model> modelFromCache(Client& client, int id, const AnimationFrame& at) {
    Ref<Model> model = client.componentAssets.models.get(id);
    if (model == nullptr) {
        const Ref<RawModel> raw = RawModel::create(client.interfaces.modelProvider, id);
        if (raw == nullptr) return nullptr;
        model = raw->createModel(client, 64, 768, -50, -10, -50);
    }
    return at.seq == nullptr ? model : at.seq->animateEntity(client, model, at.frame, at.nextFrame, at.time);
}

} // namespace

Ref<Model> Component::getModel(Client& client, const AnimationFrame& at, bool active, Borrowed<PlayerAppearance> appearance) const {
    client.componentAssets.loadFailed = false;
    const int id = active ? activeModelId : modelId;
    Ref<Model> model;
    switch (active ? activeModelType : modelType) {
    case FROM_CACHE:
        if (id == -1) return nullptr;
        model = modelFromCache(client, id, at);
        break;
    case NPC_HEAD: model = client.npcTypes.get(id)->getHeadModel(client, at); break;
    case PLAYER_HEAD:
        if (appearance == nullptr) return nullptr;
        model = appearance->getHeadModel(client, at);
        break;
    case OBJECT: model = client.objTypes.get(id)->getModel(client, at.nextFrame, at.time, at.seq, 10, at.frame); break;
    case NPC_BODY: {
        BodyPose pose;
        pose.action = at;
        model = client.npcTypes.get(id)->getBodyModel(client, pose);
        break;
    }
    case OTHER_HEAD:  // described by the number
        if (appearance == nullptr) return nullptr;
        model = appearance->getHeadModel(client, ushr(modelId, 16), modelId & 0xFFFF, modelFrameCycle, at);
        break;
    default: return nullptr;
    }
    client.componentAssets.loadFailed = model == nullptr;
    return model;
}

} // namespace rt4
