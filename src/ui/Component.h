// A part of an interface. There are two kinds: the older ones say in the cache what they show and what
// a click does; for the newer ones scripts do most of that.
#ifndef RT4_COMPONENT_H
#define RT4_COMPONENT_H

#include <cstdint>

#include "config/ServerActiveProperties.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/ObjectCache.h"
#include "core/Text.h"
#include "script/ScriptValue.h"

namespace rt4 {

class Buffer;
class Font;
class IndexedSprite;
class Model;
class PlayerAppearance;
struct AnimationFrame;
class SeqType;
class Sprite;

class Component : public Object {
public:
    enum Type { LAYER, UNUSED, INVENTORY, RECTANGLE, TEXT, SPRITE, MODEL, INVENTORY_AS_TEXT, TOOLTIP, LINE };
    // What the client fills in itself, by clientCode
    enum Contents { GAME = 1337, MINI_MAP = 1338, COMPASS = 1339, WORLD_MAP = 1400, WORLD_MAP_OVERVIEW = 1401, FLAMES = 1402, LOGIN_SCENE = 1403, STATISTICS = 1405, CLICK_HINT = 1406 };
    enum ModelKind { NO_MODEL, FROM_CACHE, NPC_HEAD, PLAYER_HEAD, OBJECT, OWN_BODY, NPC_BODY, OTHER_HEAD };

    int id = -1;       // the interface's number and its own in that
    int childId = -1;  // among those that scripts made in the component of that id, or -1
    int type = LAYER;
    bool isNewer = false;
    int clientCode = 0;
    Array<Ref<Component>> children;  // that scripts made in this one

    // ---- Where it is, in the layer (or -1: in the interface) ----
    int layer = -1;
    int baseX = 0, baseY = 0, baseWidth = 0, baseHeight = 0;
    int8_t xMode = 0, yMode = 0, widthMode = 0, heightMode = 0;  // what those stand for: see InterfaceLayout
    int aspectWidth = 1, aspectHeight = 1;
    int x = 0, y = 0, width = 0, height = 0;
    bool hidden = false;
    bool blocksMouse = false;  // for what is below it
    int contentWidth = 0, contentHeight = 0;  // of a layer that can be scrolled, or 0
    int scrollX = 0, scrollY = 0;
    int area = -1, areaCycle = -1;  // of the screen, and when it was drawn there

    // ---- How it looks. active: when the value scripts say so; over: with the mouse on it ----
    int color = 0, activeColor = 0, overColor = 0, activeOverColor = 0;
    int alpha = 0;
    int hoverLayer = -1;  // is shown while the mouse is on this
    bool filled = false;
    int lineWidth = 1;
    bool lineFlipped = false;

    Text text, activeText;
    int font = -1;
    int halign = 0, valign = 0, vpadding = 0;
    bool shadowed = false;

    int spriteId = -1, activeSpriteId = -1;
    int angle2d = 0;
    bool hasAlpha = false, isTiled = false, vFlip = false, hFlip = false;
    int outlineThickness = 0;
    int shadowColor = 0;
    UniqueArray<int> clickMaskStart, clickMaskWidth;  // of each line of the sprite

    int modelType = FROM_CACHE, activeModelType = FROM_CACHE;
    int modelId = 0, activeModelId = -1;
    int modelSeqId = -1, activeModelSeqId = -1;
    int seqFrame = 0, seqNextFrame = 1, seqCycle = 0;
    int modelFrameCycle = -1;
    int modelXAngle = 0, modelYAngle = 0, modelYOffset = 0;
    int modelXOffset = 0, modelZOffset = 0;
    int modelOriginX = 0, modelOriginY = 0;
    int modelZoom = 100;
    int modelRotationSpeed = 0;
    int modelViewportWidth = 0, modelViewportHeight = 0;
    int16_t modelNearClip = 3000, modelViewAngle = 0;
    bool modelOrtho = false, modelTransparent = false;

    int objId = -1, objCount = 0;  // an item it shows
    bool objDrawText = true;

    // ---- An inventory ----
    UniqueArray<int> objTypes, objCounts;  // the items' numbers are one higher here
    int invMarginX = 0, invMarginY = 0;
    UniqueArray<int> invOffsetX, invOffsetY, invSprite;  // of the first slots
    UniqueArray<Text> invOptions;

    // ---- What the user can do with it ----
    ServerActiveProperties properties;  // unless the server has said something else
    int buttonType = 0;
    Text option;             // of an older one
    UniqueArray<Text> ops;         // of a newer one
    UniqueArray<int> opCursors;    // the mouse's, while one of the ops is on top
    Text optionBase;         // what they are for
    Text useVerb, useName;   // when it can be used on something
    int targetCursor = -1, defaultTargetCursor = -1;
    int dragDeadzone = 0, dragDeadtime = 0;       // so far or long isn't dragging yet
    bool dragRenderBehavior = false;              // it stays within its layer, and isn't see-through
    int dragParentId = -1, dragParentChild = -1;  // what it can be dragged in, if a script says so
    Array<int8_t> keyCodes, keyModifiers;         // that do an option
    UniqueArray<int> keyRepeatDelays, keyRepeatTimers;
    bool isHeld = false, isHovered = false;       // by the mouse, as its scripts know

    // ---- Older ones: small programs that calculate a value, and what makes it active ----
    UniqueArray<UniqueArray<int>> valueScripts;
    UniqueArray<int> comparisons, comparedWith;

    // ---- Newer ones: scripts for when something happens ----
    bool hasScripts = false;
    ScriptCall onLoad, onTimer, onResize, onWidgetsOpenClose, onDialogAbort, onMinimapUnlock;
    ScriptCall onMouseOver, onMouseRepeat, onMouseLeave, onClickRepeat, onDrag, onHold, onRelease, onScroll;
    ScriptCall onDragStart, onDragRelease;
    ScriptCall onOptionClick, onUse, onUseWith, onKey;
    ScriptCall onVarpTransmit, onVarcTransmit, onVarcstrTransmit, onInvTransmit, onStatTransmit;
    ScriptCall onMsg, onFriendTransmit, onClanTransmit, onStockTransmit, onMiscTransmit;
    // Which of the variables and so on they are for
    UniqueArray<int> varpTriggers, varcTriggers, varcstrTriggers, inventoryTriggers, statTriggers;
    // What they have seen of their changes
    int varpsSeen = 0, varcsSeen = 0, varcstrsSeen = 0, inventoriesSeen = 0, statsSeen = 0;
    int lastTransmitTimer = -1;

    Component();

    void decodeOlder(Buffer& in);
    void decodeNewer(Buffer& in);

    void setOp(const Text& op, int index);
    void setOpCursor(int index, int cursor);
    struct Point { int x, y; };
    Point slotPosition(int slot) const;  // of an inventory, from its corner
    void swapObjs(int slot, int other);
    bool buildClickMask();  // or false if the sprite isn't loaded

    // ---- What it shows, or null; and whether that is because it isn't loaded yet ----
    static bool loadFailed;
    Ref<Sprite> getSprite(bool active) const;
    Ref<Sprite> getInvSprite(int slot) const;
    Ref<Font> getFont(ArrayView<const Ref<IndexedSprite>> nameIcons) const;
    Ref<Model> getModel(const AnimationFrame& at, bool active, Borrowed<PlayerAppearance> appearance) const;

    static ObjectCache<Ref<Sprite>> sprites;
    static ObjectCache<Ref<Model>> models;
    static ObjectCache<Ref<Font>> fonts;
    static void clean();  // some of what wasn't used lately
    static void removeOld();
    static void clear();

private:
    ScriptCall decodeScript(Buffer& in);
};

} // namespace rt4

#endif
