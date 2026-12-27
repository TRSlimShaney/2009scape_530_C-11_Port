#include "ui/MenuEntries.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "client/Client.h"
#include "config/LocType.h"
#include "config/LocTypeList.h"
#include "config/NpcType.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/LocalizedText.h"
#include "graphics/Model.h"
#include "graphics/Rasteriser.h"
#include "ui/Component.h"
#include "ui/HeldItem.h"
#include "ui/InterfaceList.h"
#include "ui/MenuActions.h"
#include "ui/MiniMenu.h"
#include "ui/Selection.h"
#include "world/GroundItems.h"
#include "world/Npc.h"
#include "world/NpcList.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/SceneGraph.h"
#include "world/User.h"
#include "graphics/ModelPicks.h"

namespace rt4 {

namespace {

typedef MiniMenu::Entry Entry;
typedef MenuActions A;

const char* const WHITE = "<col=ffffff>";
const char* const NPC_COLOR = "<col=ffff00>";
const char* const LOC_COLOR = "<col=00ffff>";
const char* const ITEM_COLOR = "<col=ff9040>";
const char* const ONTO = " -> ";

const int NPC_ACTIONS[] = {A::NPC_1, A::NPC_2, A::NPC_3, A::NPC_4, A::NPC_5};
const int PLAYER_ACTIONS[] = {A::PLAYER_1, A::PLAYER_2, A::PLAYER_3, A::PLAYER_4, A::PLAYER_5, A::PLAYER_6, A::PLAYER_7, A::PLAYER_8};
const int LOC_ACTIONS[] = {A::LOC_1, A::LOC_2, A::LOC_3, A::LOC_4, A::LOC_5};
const int GROUND_ITEM_ACTIONS[] = {A::GROUND_ITEM_1, A::GROUND_ITEM_2, A::GROUND_ITEM_3, A::GROUND_ITEM_4, A::GROUND_ITEM_5};
const int ITEM_ACTIONS[] = {A::ITEM_1, A::ITEM_2, A::ITEM_3, A::ITEM_4, A::ITEM_5};
const int INVENTORY_ACTIONS[] = {A::INVENTORY_1, A::INVENTORY_2, A::INVENTORY_3, A::INVENTORY_4, A::INVENTORY_5};

// A thing the options are for: what the entries for it have in common
struct Thing {
    Text name;
    int64_t key;
    int a, b;

    void add(const Text& op, int action, int cursor = -1) const { theClient().miniMenu.add(Entry(op, name, action, key, a, b, cursor)); }

    // The first is to end up on top.
    void addOptions(ArrayView<const Text> options, const int* actions, int first, int last) const {
        for (int i = last; i >= first && !options.empty(); i--) {
            if (options.at(i) != nullptr) add(options.at(i), actions[i]);
        }
    }

    void addUse(int action) const { theClient().miniMenu.add(Entry(LocalizedText::of(Phrase::USE), theClient().selection.itemName + ONTO + name, action, key, a, b, theClient().miniMenu.useCursor)); }
    void addSelected(int action) const { theClient().miniMenu.add(Entry(theClient().selection.verb, theClient().selection.name + ONTO + name, action, key, a, b, theClient().selection.cursor)); }
};

// Some types have a cursor of their own for up to two of their options.
template <typename Type>
int cursorOf(const Type& type, int option) {
    if (option == type.cursor2Op) return type.cursor2;
    return option == type.cursor1Op ? type.cursor1 : -1;
}

bool isAttack(const Text& option) { return theClient().game == 0 && option.equalsIgnoreCase(LocalizedText::of(Phrase::ATTACK)); }

// ---- In the world ----

// Green if it is weak, red if it is strong
const char* colorOfLevel(int level) {
    const int above = level - theClient().players.self->combatLevel;
    if (above > 9) return "<col=ff0000>";
    if (above > 6) return "<col=ff3000>";
    if (above > 3) return "<col=ff7000>";
    if (above > 0) return "<col=ffb000>";
    if (above < -9) return "<col=00ff00>";
    if (above < -6) return "<col=40ff00>";
    if (above < -3) return "<col=80ff00>";
    return above < 0 ? "<col=c0ff00>" : "<col=ffff00>";
}

const Text& levelLabel() { return theClient().game == 1 ? LocalizedText::of(Phrase::RATING) : LocalizedText::of(Phrase::LEVEL); }

void addNpc(const Ref<NpcType>& original, int id, int x, int y) {
    if (theClient().miniMenu.size() >= 400) return;
    const Ref<NpcType> shown = original->variants ? original->getVariant() : original;
    if (shown == nullptr || !shown->interactive) return;
    const NpcType& type = *shown;
    Text name = NPC_COLOR + type.name;
    if (type.combatLevel != 0) name = name + colorOfLevel(type.combatLevel) + " (" + levelLabel() + Text::number(type.combatLevel) + ")";
    const Thing npc{name, id, x, y};
    if (theClient().selection.kind == Selection::ITEM) {
        npc.addUse(A::ITEM_ON_NPC);
    } else if (theClient().selection.kind == Selection::COMPONENT) {
        if (theClient().selection.isUsableOn(Selection::NPCS, type.params)) npc.addSelected(A::COMPONENT_ON_NPC);
    } else {
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr && !isAttack(type.ops.at(i))) npc.add(type.ops.at(i), NPC_ACTIONS[i], cursorOf(type, i));
        }
        // To attack is on top of the others, but not if the NPC is stronger.
        const int later = type.combatLevel > theClient().players.self->combatLevel ? A::LATER : 0;
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr && isAttack(type.ops.at(i))) npc.add(type.ops.at(i), NPC_ACTIONS[i] + later, type.attackCursor);
        }
        npc.add(LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_NPC, theClient().miniMenu.examineCursor);
    }
}

// Whether the levels are close enough to fight in the wilderness, where that matters
bool isInCombatRange(const Player& other) {
    const Player& self = *theClient().players.self;
    if (self.combatRange == -1 || other.combatRange == -1) return true;
    const int most = std::max<int>(self.combatLevel, other.combatLevel) / 10 + std::min<int>(self.combatRange, other.combatRange) + 5;
    return std::abs(self.combatLevel - other.combatLevel) <= most;
}

Text describe(const Player& player) {
    if (player.skill != 0) return player.getName() + " (" + LocalizedText::of(Phrase::SKILL) + Text::number(player.skill) + ")";
    const char* const color = isInCombatRange(player) ? colorOfLevel(player.combatLevel) : WHITE;
    Text level = Text::number(player.combatLevel);
    const int summoning = player.combatLevelWithSummoning - player.combatLevel;
    if (summoning > 0) level = level + "+" + Text::number(summoning);
    return player.getName() + color + " (" + levelLabel() + level + ")";
}

bool isPlayerOptionLater(int option, const Player& other) {
    if (!isAttack(theClient().user.options.at(option))) return theClient().user.secondaryOptions.at(option);
    const Player& self = *theClient().players.self;
    if (self.team != 0 && other.team != 0) return self.team == other.team;
    return other.combatLevel > self.combatLevel;
}

void addPlayer(const Ref<Player>& other, int id, int x, int y) {
    if (other == theClient().players.self || theClient().miniMenu.size() >= 400) return;
    const Text name = WHITE + describe(*other);
    const Thing player{name, id, x, y};
    if (theClient().selection.kind == Selection::ITEM) {
        player.addUse(A::ITEM_ON_PLAYER);
    } else if (theClient().selection.kind == Selection::COMPONENT) {
        if (theClient().selection.isUsableOn(Selection::PLAYERS)) player.addSelected(A::COMPONENT_ON_PLAYER);
    } else {
        for (int i = 7; i >= 0; i--) {
            if (theClient().user.options.at(i) == nullptr) continue;
            player.add(theClient().user.options.at(i), PLAYER_ACTIONS[i] + (isPlayerOptionLater(i, *other) ? A::LATER : 0), theClient().user.cursors.at(i));
        }
    }
    for (Entry& entry : theClient().miniMenu.entries) {
        if (entry.action != A::WALK) continue;
        entry.name = name;
        break;
    }
}

int sizeOf(const Npc& npc) { return npc.type->size; }
int sizeOf(const Player& player) { return player.getSize(); }

// The tiles that someone who isn't walking stands on, in fine units
struct Place {
    int x, y, size;

    template <typename Person>
    explicit Place(const Person& person) : x(person.xFine + 64 - sizeOf(person) * 64), y(person.yFine + 64 - sizeOf(person) * 64), size(sizeOf(person)) {}

    bool contains(const Place& other) const {
        return other.x >= x && other.y >= y && other.size <= size - ((other.x - x) >> 7) && other.size <= size - ((other.y - y) >> 7);
    }
};

// Whoever stands on the same tiles is listed as well, as they can't be told apart.
template <typename Person>
void addOthersAt(const Person& person, int x, int y) {
    const Place place(person);
    const PathingEntity* const self = &person;
    for (int i = 0; i < theClient().npcs.size; i++) {
        const int id = theClient().npcs.ids[i];
        const Ref<Npc> npc = theClient().npcs.npcs.at(id);
        if (npc != nullptr && npc.get() != self && place.contains(Place(*npc))) addNpc(npc->type, id, x, y);
    }
    for (int i = 0; i < theClient().players.size; i++) {
        const int id = theClient().players.ids[i];
        const Ref<Player> player = theClient().players.players.at(id);
        if (player != nullptr && player.get() != self && place.contains(Place(*player))) addPlayer(player, id, x, y);
    }
}

bool isAtMiddle(const PathingEntity& person, int size) {
    const int middle = (size & 1) == 0 ? 0 : 64;
    return (person.xFine & 127) == middle && (person.yFine & 127) == middle;
}

void addLoc(int64_t key, int id, int x, int y) {
    const Ref<LocType> original = theClient().locTypes.get(id);
    const Ref<LocType> shown = original->variants ? original->getVariant() : original;
    if (shown == nullptr) return;
    const LocType& type = *shown;
    const Thing loc{LOC_COLOR + type.name, key, x, y};
    if (theClient().selection.kind == Selection::ITEM) {
        loc.addUse(A::ITEM_ON_LOC);
    } else if (theClient().selection.kind == Selection::COMPONENT) {
        if (theClient().selection.isUsableOn(Selection::LOCS, type.params)) loc.addSelected(A::COMPONENT_ON_LOC);
    } else {
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr) loc.add(type.ops.at(i), LOC_ACTIONS[i], cursorOf(type, i));
        }
        Thing{loc.name, type.id, x, y}.add(LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_LOC, theClient().miniMenu.examineCursor);
    }
}

void addGroundItems(int x, int y) {
    const GroundItems::Items& items = theClient().groundItems.at(theClient().user.plane, x, y);
    for (auto each = items.rbegin(); each != items.rend(); ++each) {
        const int id = (*each)->obj;
        const ObjType& type = *theClient().objTypes.get(id);
        const Thing item{ITEM_COLOR + type.name, id, x, y};
        if (theClient().selection.kind == Selection::ITEM) {
            item.addUse(A::ITEM_ON_GROUND_ITEM);
        } else if (theClient().selection.kind == Selection::COMPONENT) {
            if (theClient().selection.isUsableOn(Selection::GROUND_ITEMS, type.params)) item.addSelected(A::COMPONENT_ON_GROUND_ITEM);
        } else {
            for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
                if (type.ops.at(i) != nullptr) item.add(type.ops.at(i), GROUND_ITEM_ACTIONS[i], cursorOf(type, i));
            }
            item.add(LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_GROUND_ITEM, theClient().miniMenu.examineCursor);
        }
    }
}

// Where the mouse is on the ground is only found out if this is chosen.
void addGround(int x, int y) {
    if (theClient().selection.kind == Selection::ITEM) return;
    if (theClient().selection.kind == Selection::COMPONENT && theClient().selection.isUsableOn(Selection::TILES)) {
        if (theClient().interfaces.getComponent(theClient().selection.componentId, theClient().selection.childId) == nullptr) theClient().selection.cancel();
        else theClient().miniMenu.add(Entry(theClient().selection.verb, " ->", A::COMPONENT_ON_TILE, 0, x, y, theClient().selection.cursor));
        return;
    }
    if (theClient().game == 1) theClient().miniMenu.add(Entry(LocalizedText::of(Phrase::FACEHERE), "", A::FACE_TILE, 0, x, y));
    theClient().miniMenu.add(Entry(theClient().miniMenu.walkText, "", A::WALK, 0, x, y));
}

// ---- In interfaces ----

void addButton(const Component& c) {
    enum Button { NONE, PLAIN, SELECTABLE, CLOSE, TOGGLE, SET_VALUE, CONTINUE };  // of the older interfaces
    const auto add = [&](const Text& op, int action, int child) { theClient().miniMenu.add(Entry(op, "", action, 0, child, c.id)); };
    switch (c.buttonType) {
    case PLAIN: add(c.option, A::BUTTON, 0); break;
    case CLOSE: add(LocalizedText::of(Phrase::CLOSE), A::CLOSE, 0); break;
    case TOGGLE: add(c.option, A::TOGGLE, 0); break;
    case SET_VALUE: add(c.option, A::SET_VALUE, 0); break;
    case CONTINUE:
        if (theClient().interfaces.waitingComponent == nullptr) add(c.option, A::CONTINUE, -1);
        break;
    case SELECTABLE: {
        if (theClient().selection.kind == Selection::COMPONENT) break;
        const Text verb = theClient().selection.verbOf(c);
        if (verb != nullptr) theClient().miniMenu.add(Entry(verb, "<col=00ff00>" + c.useName, A::USE_COMPONENT, 0, -1, c.id));
        break;
    }
    default: break;
    }
}

void addItem(const Component& c, const ServerActiveProperties& properties, int slot) {
    const ObjType& type = *theClient().objTypes.get(c.objTypes.at(slot) - 1);
    const Thing item{ITEM_COLOR + type.name, type.id, slot, c.id};
    const bool hasOptions = properties.isObjOpsEnabled();
    if (theClient().selection.kind == Selection::ITEM && hasOptions) {
        if (theClient().selection.inventoryId != c.id || theClient().selection.itemSlot != slot) item.addUse(A::ITEM_ON_ITEM);
    } else if (theClient().selection.kind == Selection::COMPONENT && hasOptions) {
        if (theClient().selection.isUsableOn(Selection::ITEMS, type.params)) item.addSelected(A::COMPONENT_ON_ITEM);
    } else {
        if (hasOptions) item.addOptions(type.iops, ITEM_ACTIONS, 3, 4);
        if (properties.isObjUseEnabled()) item.add(LocalizedText::of(Phrase::USE), A::USE_ITEM, theClient().miniMenu.useCursor);
        if (hasOptions) item.addOptions(type.iops, ITEM_ACTIONS, 0, 2);
        item.addOptions(c.invOptions, INVENTORY_ACTIONS, 0, 4);
        item.add(LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_ITEM, theClient().miniMenu.examineCursor);
    }
}

void addInventory(const Component& c, const ServerActiveProperties& properties, int mouseX, int mouseY) {
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        const Component::Point corner = c.slotPosition(slot);
        if (mouseX < corner.x || mouseX >= corner.x + 32 || mouseY < corner.y || mouseY >= corner.y + 32) continue;
        theClient().heldItem.hovered = const_cast<Component*>(&c);
        theClient().heldItem.hoveredSlot = slot;
        if (c.objTypes.at(slot) > 0) addItem(c, properties, slot);
    }
}

void addOptions(const Component& c, const ServerActiveProperties& properties, int first, int last, int action) {
    for (int i = last; i >= first; i--) {
        const Text op = theClient().interfaces.getOp(c, i);
        if (op == nullptr) continue;
        const bool isOn = properties.isButtonEnabled(i) || c.onOptionClick != nullptr;
        const int cursor = isOn && !c.opCursors.empty() && i < c.opCursors.length() ? c.opCursors.at(i) : -1;
        theClient().miniMenu.add(Entry(op, c.optionBase, action, i + 1, c.childId, c.id, cursor));
    }
}

} // namespace

void MenuEntries::addComponent(const Component& c, int mouseX, int mouseY) {
    const ServerActiveProperties properties = theClient().interfaces.getServerActiveProperties(c);
    addButton(c);
    if (c.type == Component::INVENTORY) addInventory(c, properties, mouseX, mouseY);
    if (!c.isNewer) return;
    if (theClient().selection.kind == Selection::COMPONENT) {
        if (!properties.isUseTarget() || !theClient().selection.isUsableOn(Selection::COMPONENTS)) return;
        theClient().miniMenu.add(Entry(theClient().selection.verb, theClient().selection.name + ONTO + c.optionBase, A::COMPONENT_ON_COMPONENT, 0, c.childId, c.id, theClient().selection.cursor));
        return;
    }
    addOptions(c, properties, 5, 9, A::LATER_OPTION);
    const Text verb = theClient().selection.verbOf(c);
    if (verb != nullptr) theClient().miniMenu.add(Entry(verb, c.optionBase, A::USE_COMPONENT, 0, c.childId, c.id));
    addOptions(c, properties, 0, 4, A::OPTION);
    if (properties.isResumePauseButtonEnabled()) theClient().miniMenu.add(Entry(LocalizedText::of(Phrase::CONTINUE), "", A::CONTINUE, 0, c.childId, c.id));
}

void MenuEntries::addScene(int x, int y, int width, int height, int mouseX, int mouseY) {
    const int left = theClient().rasteriser.screenLowerX, right = theClient().rasteriser.screenUpperX, top = theClient().rasteriser.screenLowerY, bottom = theClient().rasteriser.screenUpperY;
    addGround(left + divide((mouseX - x) * (right - left), width), top + divide((mouseY - y) * (bottom - top), height));

    enum Kind { PLAYER, NPC, LOC, GROUND_ITEMS };
    int64_t last = -1;
    for (const int64_t key : theClient().picks.keys) {
        if (key == last) continue;
        last = key;
        const int tileX = (int)key & 127, tileY = (int)key >> 7 & 127, id = (int)(key >> 32) & 0x7FFFFFFF;
        switch ((int)key >> 29 & 3) {
        case PLAYER: {
            const Ref<Player> player = theClient().players.players.at(id);
            if (isAtMiddle(*player, 1)) addOthersAt(*player, tileX, tileY);
            addPlayer(player, id, tileX, tileY);
            break;
        }
        case NPC: {
            const Ref<Npc> npc = theClient().npcs.npcs.at(id);
            if (isAtMiddle(*npc, npc->type->size)) addOthersAt(*npc, tileX, tileY);
            addNpc(npc->type, id, tileX, tileY);
            break;
        }
        case LOC:
            if (theClient().scene.hasKey(theClient().user.plane, tileX, tileY, key)) addLoc(key, id, tileX, tileY);
            break;
        case GROUND_ITEMS: addGroundItems(tileX, tileY); break;
        }
    }
}

} // namespace rt4
