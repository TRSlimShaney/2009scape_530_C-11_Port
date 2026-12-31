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


Component::Component() : text("") {}
Component::Older::Older() : option(LocalizedText::of(Phrase::OK)) {}

// ---- From the cache ----------------------------------------------------------------------------

void Component::decodeOlder(Buffer& in) {
    enum { SWAP_ITEMS = 28, REPLACE_ITEMS = 29, USE_ITEM_OPTIONS = 30, USE_ITEMS = 31 };
    enum Button { PLAIN = 1, SELECTABLE = 2, TOGGLE = 4, SET_VALUE = 5, CONTINUE = 6 };
    enum { OF_CELLS = 3 };
    Allowed allowed;
    isNewer = false;
    type = in.g1();
    older.set(&Older::buttonType, in.g1());
    clientCode = in.g2();
    baseX = in.g2b();
    baseY = in.g2b();
    baseWidth = in.g2();
    baseHeight = in.g2();
    alpha = in.g1();
    layer = readIdOrNone(in);
    if (layer != -1) layer += id & ~0xFFFF;
    older.set(&Older::hoverLayer, readIdOrNone(in));
    const int comparisonCount = in.g1();
    if (comparisonCount > 0) {
        older.edit().comparisons = UniqueArray<int>(comparisonCount);
        older.edit().comparedWith = UniqueArray<int>(comparisonCount);
        for (int i = 0; i < comparisonCount; i++) {
            older.edit().comparisons.at(i) = in.g1();
            older.edit().comparedWith.at(i) = in.g2();
        }
    }
    const int scriptCount = in.g1();
    if (scriptCount > 0) {
        older.edit().valueScripts = UniqueArray<UniqueArray<int>>(scriptCount);
        for (UniqueArray<int>& script : older.edit().valueScripts) {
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
        items.edit().objCounts = UniqueArray<int>(baseWidth * baseHeight);
        items.edit().objTypes = UniqueArray<int>(baseWidth * baseHeight);
        allowed.add(SWAP_ITEMS, readFlag(in));
        allowed.add(USE_ITEM_OPTIONS, readFlag(in));
        allowed.add(USE_ITEMS, readFlag(in));
        allowed.add(REPLACE_ITEMS, readFlag(in));
        items.set(&Items::marginX, in.g1());
        items.set(&Items::marginY, in.g1());
        items.edit().offsetX = UniqueArray<int>(PLACED_SLOTS);
        items.edit().offsetY = UniqueArray<int>(PLACED_SLOTS);
        items.edit().sprites = UniqueArray<int>(PLACED_SLOTS);
        for (int i = 0; i < PLACED_SLOTS; i++) {
            items.edit().sprites.at(i) = -1;
            if (!readFlag(in)) continue;
            items.edit().offsetX.at(i) = in.g2b();
            items.edit().offsetY.at(i) = in.g2b();
            items.edit().sprites.at(i) = in.g4();
        }
        items.edit().options = allowed.readOptions(in);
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
        older.set(&Older::activeText, in.gjstr());
    }
    if (type == UNUSED || type == RECTANGLE || type == TEXT) color = in.g4();
    if (type == RECTANGLE || type == TEXT) {
        older.set(&Older::activeColor, in.g4());
        older.set(&Older::overColor, in.g4());
        older.set(&Older::activeOverColor, in.g4());
    }
    if (type == SPRITE) {
        spriteId = in.g4();
        older.set(&Older::activeSpriteId, in.g4());
    }
    if (type == MODEL) {
        model.set(&ModelView::id, readIdOrNone(in));
        model.set(&ModelView::activeId, readIdOrNone(in));
        model.set(&ModelView::seqId, readIdOrNone(in));
        model.set(&ModelView::activeSeqId, readIdOrNone(in));
        model.set(&ModelView::zoom, in.g2());
        model.set(&ModelView::xAngle, in.g2());
        model.set(&ModelView::yAngle, in.g2());
    }
    if (type == INVENTORY_AS_TEXT) {
        widthMode = heightMode = OF_CELLS;
        items.edit().objCounts = UniqueArray<int>(baseWidth * baseHeight);
        items.edit().objTypes = UniqueArray<int>(baseWidth * baseHeight);
        halign = in.g1();
        font = readIdOrNone(in);
        shadowed = readFlag(in);
        color = in.g4();
        items.set(&Items::marginX, in.g2b());
        items.set(&Items::marginY, in.g2b());
        allowed.add(USE_ITEM_OPTIONS, readFlag(in));
        items.edit().options = allowed.readOptions(in);
    }
    if (type == TOOLTIP) text = in.gjstr();
    const int buttonType = older->buttonType;
    if (buttonType == SELECTABLE || type == INVENTORY) {
        use.set(&Use::verb, in.gjstr());
        use.set(&Use::name, in.gjstr());
        allowed.bits |= (in.g2() & 0x3F) << 11;  // what it can be used on
    }
    if (buttonType == PLAIN || buttonType == TOGGLE || buttonType == SET_VALUE || buttonType == CONTINUE) {
        Text option = in.gjstr();
        if (option.length() == 0) option = buttonType == PLAIN ? LocalizedText::of(Phrase::OK) : buttonType == CONTINUE ? LocalizedText::of(Phrase::CONTINUE) : LocalizedText::of(Phrase::SELECT);
        older.set(&Older::option, option);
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
        look.set(&Look::angle2d, in.g2());
        const int flags = in.g1();
        isTiled = (flags & 1) != 0;
        hasAlpha = (flags & 2) != 0;
        alpha = in.g1();
        look.set(&Look::outlineThickness, in.g1());
        look.set(&Look::shadowColor, in.g4());
        vFlip = readFlag(in);
        hFlip = readFlag(in);
    }
    if (type == MODEL) {
        model.set(&ModelView::id, readIdOrNone(in));
        model.set(&ModelView::originX, in.g2b());
        model.set(&ModelView::originY, in.g2b());
        model.set(&ModelView::xAngle, in.g2());
        model.set(&ModelView::yAngle, in.g2());
        model.set(&ModelView::yOffset, in.g2());
        model.set(&ModelView::zoom, in.g2());
        model.set(&ModelView::seqId, readIdOrNone(in));
        model.set(&ModelView::isOrtho, readFlag(in));
        model.set(&ModelView::viewAngle, (int16_t)in.g2());
        model.set(&ModelView::nearClip, (int16_t)in.g2());
        model.set(&ModelView::isTransparent, readFlag(in));
        if (widthMode != 0) model.set(&ModelView::viewportWidth, in.g2());
        if (heightMode != 0) model.set(&ModelView::viewportHeight, in.g2());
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
        look.set(&Look::lineWidth, in.g1());
        color = in.g4();
        look.set(&Look::lineFlipped, readFlag(in));
    }
    const int allowed = in.g3();

    // The keys: the upper half of the first byte is which option, from 1; the lower one belongs to the delay
    while (const int first = in.g1()) {
        const int MOST = 10, NEVER = 0xFFF;
        if (keys->codes == nullptr) {
            keys.edit().repeatDelays = UniqueArray<int>(MOST);
            keys.edit().codes = Array<int8_t>(MOST);
            keys.edit().modifiers = Array<int8_t>(MOST);
        }
        const int key = (first >> 4) - 1, delay = (first & 0xF) << 8 | in.g1();
        keys.edit().repeatDelays.at(key) = delay == NEVER ? -1 : delay;
        keys->codes.at(key) = in.g1b();
        keys->modifiers.at(key) = in.g1b();
    }
    handling.set(&Handling::optionBase, in.gjstr());
    const int counts = in.g1(), opCount = counts & 0xF, cursorCount = counts >> 4;
    if (opCount > 0) {
        ops = UniqueArray<Text>(opCount);
        for (Text& op : ops) op = in.gjstr();
    }
    // There are two of these at most, and there is only room up to the first.
    for (int i = 0; i < std::min(cursorCount, 2); i++) {
        const int index = in.g1();
        if (i == 0) makeRoom(handling.edit().opCursors, index, -1);
        handling.edit().opCursors.at(index) = in.g2();
    }
    handling.set(&Handling::dragDeadzone, in.g1());
    handling.set(&Handling::dragDeadtime, in.g1());
    handling.set(&Handling::dragRenderBehavior, readFlag(in));
    use.set(&Use::verb, in.gjstr());
    int targetParam = -1;
    if (ServerActiveProperties(allowed, -1).getTargetMask() != 0) {
        targetParam = readIdOrNone(in);
        use.set(&Use::cursor, readIdOrNone(in));
        use.set(&Use::defaultCursor, readIdOrNone(in));
    }
    properties = ServerActiveProperties(allowed, targetParam);
    for (const ScriptCalls::Event event : {ScriptCalls::LOAD, ScriptCalls::MOUSE_OVER, ScriptCalls::MOUSE_LEAVE, ScriptCalls::USE_WITH, ScriptCalls::USE, ScriptCalls::VARP_TRANSMIT, ScriptCalls::INV_TRANSMIT,
             ScriptCalls::STAT_TRANSMIT, ScriptCalls::TIMER, ScriptCalls::OPTION_CLICK, ScriptCalls::MOUSE_REPEAT, ScriptCalls::CLICK_REPEAT, ScriptCalls::DRAG, ScriptCalls::RELEASE,
             ScriptCalls::HOLD, ScriptCalls::DRAG_START, ScriptCalls::DRAG_RELEASE, ScriptCalls::SCROLL, ScriptCalls::VARC_TRANSMIT, ScriptCalls::VARCSTR_TRANSMIT}) {
        scripts.set(event, decodeScript(in));
    }
    for (UniqueArray<int> Changes::* const triggers : {&Changes::varpTriggers, &Changes::inventoryTriggers, &Changes::statTriggers, &Changes::varcTriggers, &Changes::varcstrTriggers}) {
        UniqueArray<int> read = readTriggers(in);
        if (!read.empty()) changes.edit().*triggers = std::move(read);
    }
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
    UniqueArray<int>& cursors = handling.edit().opCursors;
    makeRoom(cursors, index, cursors.empty() ? 0 : -1);
    cursors.at(index) = cursor;
}

Component::Point Component::slotPosition(int slot) const {
    const int SIZE = 32;
    Point corner{slot % baseWidth * (items->marginX + SIZE), slot / baseWidth * (items->marginY + SIZE)};
    if (slot < PLACED_SLOTS) {
        corner.x += items->offsetX.at(slot);
        corner.y += items->offsetY.at(slot);
    }
    return corner;
}

void Component::swapObjs(int slot, int other) {
    Items& all = items.edit();
    std::swap(all.objTypes.at(slot), all.objTypes.at(other));
    std::swap(all.objCounts.at(slot), all.objCounts.at(other));
}

// Of each line, only the first stretch counts.
bool Component::buildClickMask(Client& client) {
    if (!clickMask->starts.empty()) return true;
    const Ref<SoftwareIndexedSprite> sprite = SpriteFile(client.interfaces.spriteProvider, spriteId).softwareIndexedSprite();
    if (sprite == nullptr) return false;
    sprite->fillBox();
    clickMask.edit().starts = UniqueArray<int>(sprite->height);
    clickMask.edit().widths = UniqueArray<int>(sprite->height);
    const auto isEmpty = [](int8_t pixel) { return pixel == 0; };
    for (int y = 0; y < sprite->height; y++) {
        const int8_t* const line = sprite->pixels.begin() + y * sprite->width;
        const int8_t* const end = line + sprite->width;
        const int8_t* start = std::find_if_not(line, end, isEmpty);
        if (start == end) start = line;  // an empty line
        clickMask.edit().starts.at(y) = (int)(start - line);
        clickMask.edit().widths.at(y) = (int)(std::find_if(start, end, isEmpty) - start);
    }
    return true;
}

// ---- What it shows -----------------------------------------------------------------------------

Ref<Sprite> Component::getInvSprite(Client& client, int slot) const {
    client.componentAssets.loadFailed = false;
    const int sprite = slot >= 0 && slot < items->sprites.length() ? items->sprites.at(slot) : -1;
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
    const int sprite = active ? older->activeSpriteId : spriteId;
    if (sprite == -1) return nullptr;
    const int64_t key = (int64_t)sprite + ((int64_t)hasAlpha << 35) + ((int64_t)look->outlineThickness << 36) + ((int64_t)vFlip << 38) + ((int64_t)hFlip << 39) + ((int64_t)look->shadowColor << 40);
    const Ref<Sprite> known = client.componentAssets.sprites.get(key);
    if (known != nullptr) return known;
    const SpriteFile file(client.interfaces.spriteProvider, sprite);
    const Ref<SoftwareSprite> made = hasAlpha ? file.softwareAlphaSprite() : file.softwareSprite();
    client.componentAssets.loadFailed = made == nullptr;
    if (client.componentAssets.loadFailed) return nullptr;
    if (vFlip) made->flipVertical();
    if (hFlip) made->flipHorizontal();
    if (look->outlineThickness > 0) made->pad(look->outlineThickness);
    if (look->outlineThickness >= 1) made->drawOutline(1);
    if (look->outlineThickness >= 2) made->drawOutline(0xFFFFFF);
    if (look->shadowColor != 0) made->drawShadow(look->shadowColor);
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
    const int id = active ? model->activeId : model->id;
    Ref<Model> shown;
    switch (active ? model->activeKind : model->kind) {
    case FROM_CACHE:
        if (id == -1) return nullptr;
        shown = modelFromCache(client, id, at);
        break;
    case NPC_HEAD: shown = client.npcTypes.get(id)->getHeadModel(client, at); break;
    case PLAYER_HEAD:
        if (appearance == nullptr) return nullptr;
        shown = appearance->getHeadModel(client, at);
        break;
    case OBJECT: shown = client.objTypes.get(id)->getModel(client, at.nextFrame, at.time, at.seq, 10, at.frame); break;
    case NPC_BODY: {
        BodyPose pose;
        pose.action = at;
        shown = client.npcTypes.get(id)->getBodyModel(client, pose);
        break;
    }
    case OTHER_HEAD:  // described by the number
        if (appearance == nullptr) return nullptr;
        shown = appearance->getHeadModel(client, ushr(model->id, 16), model->id & 0xFFFF, model->frameCycle, at);
        break;
    default: return nullptr;
    }
    client.componentAssets.loadFailed = shown == nullptr;
    return shown;
}

} // namespace rt4
