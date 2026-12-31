// A part of an interface. There are two kinds: the older ones say in the cache what they show and what
// a click does; for the newer ones scripts do most of that.
#ifndef RT4_COMPONENT_H
#define RT4_COMPONENT_H

#include <cstdint>

#include "config/ServerActiveProperties.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/ObjectCache.h"
#include "core/Rare.h"
#include "core/Text.h"
#include "script/ScriptCalls.h"
#include "script/ScriptValue.h"

namespace rt4 {

class Client;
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

    enum : uint16_t { NONE = 0xFFFF, UNKNOWN = 0xFFFE };  // for firstInside and nextBeside

    int id = -1;       // the interface's number and its own in that
    int childId = -1;  // among those that scripts made in the component of that id, or -1
    int type = LAYER;
    bool isNewer = false;
    uint16_t firstInside = UNKNOWN;  // for LayerParts: the first component in this layer
    int clientCode = 0;
    Array<Ref<Component>> children;  // that scripts made in this one

    // ---- What only some have ----
    struct ModelView {
        int kind = FROM_CACHE, activeKind = FROM_CACHE;
        int id = 0, activeId = -1;
        int seqId = -1, activeSeqId = -1;
        int seqFrame = 0, seqNextFrame = 1, seqCycle = 0;
        int frameCycle = -1;
        int xAngle = 0, yAngle = 0, yOffset = 0;
        int xOffset = 0, zOffset = 0;
        int originX = 0, originY = 0;
        int zoom = 100;
        int rotationSpeed = 0;
        int viewportWidth = 0, viewportHeight = 0;
        int16_t nearClip = 3000, viewAngle = 0;
        bool isOrtho = false, isTransparent = false;
    };
    struct Items {  // of an inventory
        UniqueArray<int> objTypes, objCounts;  // the items' numbers are one higher here
        int marginX = 0, marginY = 0;
        UniqueArray<int> offsetX, offsetY, sprites;  // of the first slots
        UniqueArray<Text> options;
    };
    struct Older {  // active: when the value scripts say so; over: with the mouse on it
        int activeColor = 0, overColor = 0, activeOverColor = 0;
        int hoverLayer = -1;  // is shown while the mouse is on this
        Text activeText = "";
        int activeSpriteId = -1;
        int buttonType = 0;
        Text option;
        // Small programs that calculate a value, and what makes it active
        UniqueArray<UniqueArray<int>> valueScripts;
        UniqueArray<int> comparisons, comparedWith;

        Older();
    };
    struct Use {  // when it can be used on something
        Text verb = "", name = "";
        int cursor = -1, defaultCursor = -1;
    };
    struct Keys {  // that do an option
        Array<int8_t> codes, modifiers;
        UniqueArray<int> repeatDelays, repeatTimers;
    };
    struct ClickMask { UniqueArray<int> starts, widths; };  // of each line of the sprite
    struct Changes {
        UniqueArray<int> varpTriggers, varcTriggers, varcstrTriggers, inventoryTriggers, statTriggers;  // the ones its scripts are for
        int varpsSeen = 0, varcsSeen = 0, varcstrsSeen = 0, inventoriesSeen = 0, statsSeen = 0;
    };
    struct Look {
        int lineWidth = 1;
        bool lineFlipped = false;
        int angle2d = 0;
        int outlineThickness = 0, shadowColor = 0;
        int aspectWidth = 1, aspectHeight = 1;
    };
    struct Handling {
        Text optionBase = "";        // what its ops are for
        UniqueArray<int> opCursors;  // the mouse's, while one of the ops is on top
        int dragDeadzone = 0, dragDeadtime = 0;       // so far or long isn't dragging yet
        bool dragRenderBehavior = false;              // it stays within its layer, and isn't see-through
        int dragParentId = -1, dragParentChild = -1;  // what it can be dragged in, if a script says so
    };
    Rare<Look> look;
    Rare<Handling> handling;
    Rare<ModelView> model;
    Rare<Items> items;
    Rare<Older> older;
    Rare<Use> use;
    Rare<Keys> keys;
    Rare<ClickMask> clickMask;
    Rare<Changes> changes;

    // ---- Where it is, in the layer (or -1: in the interface) ----
    int layer = -1;
    int baseX = 0, baseY = 0, baseWidth = 0, baseHeight = 0;
    int8_t xMode = 0, yMode = 0, widthMode = 0, heightMode = 0;  // what those stand for: see InterfaceLayout
    int x = 0, y = 0, width = 0, height = 0;
    bool hidden = false;
    bool blocksMouse = false;  // for what is below it
    uint16_t nextBeside = UNKNOWN;  // for LayerParts: the next one in the same layer
    int contentWidth = 0, contentHeight = 0;  // of a layer that can be scrolled, or 0
    int scrollX = 0, scrollY = 0;
    int area = -1, areaCycle = -1;  // of the screen, and when it was drawn there

    // ---- How it looks ----
    int color = 0;
    int alpha = 0;
    bool filled = false;

    Text text;
    int font = -1;
    int halign = 0, valign = 0, vpadding = 0;
    bool shadowed = false;

    int spriteId = -1;
    bool hasAlpha = false, isTiled = false, vFlip = false, hFlip = false;

    int objId = -1, objCount = 0;  // an item it shows
    bool objDrawText = true;

    // ---- What the user can do with it ----
    ServerActiveProperties properties;  // unless the server has said something else
    UniqueArray<Text> ops;         // of a newer one
    bool isHeld = false, isHovered = false;       // by the mouse, as its scripts know

    // ---- Newer ones: scripts for when something happens ----
    bool hasScripts = false;
    ScriptCalls scripts;
    int lastTransmitTimer = -1;

    Component();

    void decodeOlder(Buffer& in);
    void decodeNewer(Buffer& in);

    void setOp(const Text& op, int index);
    void setOpCursor(int index, int cursor);
    struct Point { int x, y; };
    Point slotPosition(int slot) const;  // of an inventory, from its corner
    void swapObjs(int slot, int other);
    bool buildClickMask(Client& client);  // or false if the sprite isn't loaded

    // ---- What it shows, or null; and whether that is because it isn't loaded yet ----
    Ref<Sprite> getSprite(Client& client, bool active) const;
    Ref<Sprite> getInvSprite(Client& client, int slot) const;
    Ref<Font> getFont(Client& client, ArrayView<const Ref<IndexedSprite>> nameIcons) const;
    Ref<Model> getModel(Client& client, const AnimationFrame& at, bool active, Borrowed<PlayerAppearance> appearance) const;


private:
    ScriptCall decodeScript(Buffer& in);
};

} // namespace rt4

#endif
