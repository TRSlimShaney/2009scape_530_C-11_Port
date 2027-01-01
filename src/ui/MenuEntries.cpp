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

    void add(Client& client, const Text& op, int action, int cursor = -1) const { client.miniMenu.add(Entry(op, name, action, key, a, b, cursor)); }

    // The first is to end up on top.
    void addOptions(Client& client, ArrayView<const Text> options, const int* actions, int first, int last) const {
        for (int i = last; i >= first && !options.empty(); i--) {
            if (options.at(i) != nullptr) add(client, options.at(i), actions[i]);
        }
    }

    void addUse(Client& client, int action) const { client.miniMenu.add(Entry(LocalizedText::of(Phrase::USE), client.selection.itemName + ONTO + name, action, key, a, b, client.miniMenu.useCursor)); }
    void addSelected(Client& client, int action) const { client.miniMenu.add(Entry(client.selection.verb, client.selection.name + ONTO + name, action, key, a, b, client.selection.cursor)); }
};

// Some types have a cursor of their own for up to two of their options.
template <typename Type>
int cursorOf(const Type& type, int option) {
    if (option == type.cursor2Op) return type.cursor2;
    return option == type.cursor1Op ? type.cursor1 : -1;
}

bool isAttack(Client& client, const Text& option) { return client.game == 0 && option.equalsIgnoreCase(LocalizedText::of(Phrase::ATTACK)); }

// ---- In the world ----

// Green if it is weak, red if it is strong
const char* colorOfLevel(Client& client, int level) {
    const int above = level - client.players.self->combatLevel;
    if (above > 9) return "<col=ff0000>";
    if (above > 6) return "<col=ff3000>";
    if (above > 3) return "<col=ff7000>";
    if (above > 0) return "<col=ffb000>";
    if (above < -9) return "<col=00ff00>";
    if (above < -6) return "<col=40ff00>";
    if (above < -3) return "<col=80ff00>";
    return above < 0 ? "<col=c0ff00>" : "<col=ffff00>";
}

const Text& levelLabel(Client& client) { return client.game == 1 ? LocalizedText::of(Phrase::RATING) : LocalizedText::of(Phrase::LEVEL); }

void addNpc(Client& client, const Ref<NpcType>& original, int id, int x, int y) {
    if (client.miniMenu.size() >= 400) return;
    const Ref<NpcType> shown = original->variants ? original->getVariant(client) : original;
    if (shown == nullptr || !shown->interactive) return;
    const NpcType& type = *shown;
    Text name = NPC_COLOR + type.name;
    if (type.combatLevel != 0) name = name + colorOfLevel(client, type.combatLevel) + " (" + levelLabel(client) + Text::number(type.combatLevel) + ")";
    const Thing npc{name, id, x, y};
    if (client.selection.kind == Selection::ITEM) {
        npc.addUse(client, A::ITEM_ON_NPC);
    } else if (client.selection.kind == Selection::COMPONENT) {
        if (client.selection.isUsableOn(Selection::NPCS, type.params)) npc.addSelected(client, A::COMPONENT_ON_NPC);
    } else {
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr && !isAttack(client, type.ops.at(i))) npc.add(client, type.ops.at(i), NPC_ACTIONS[i], cursorOf(type, i));
        }
        // To attack is on top of the others, but not if the NPC is stronger.
        const int later = type.combatLevel > client.players.self->combatLevel ? A::LATER : 0;
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr && isAttack(client, type.ops.at(i))) npc.add(client, type.ops.at(i), NPC_ACTIONS[i] + later, type.attackCursor);
        }
        npc.add(client, LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_NPC, client.miniMenu.examineCursor);
    }
}

// Whether the levels are close enough to fight in the wilderness, where that matters
bool isInCombatRange(Client& client, const Player& other) {
    const Player& self = *client.players.self;
    if (self.combatRange == -1 || other.combatRange == -1) return true;
    const int most = std::max<int>(self.combatLevel, other.combatLevel) / 10 + std::min<int>(self.combatRange, other.combatRange) + 5;
    return std::abs(self.combatLevel - other.combatLevel) <= most;
}

Text describe(Client& client, const Player& player) {
    if (player.skill != 0) return player.getName(client) + " (" + LocalizedText::of(Phrase::SKILL) + Text::number(player.skill) + ")";
    const char* const color = isInCombatRange(client, player) ? colorOfLevel(client, player.combatLevel) : WHITE;
    Text level = Text::number(player.combatLevel);
    const int summoning = player.combatLevelWithSummoning - player.combatLevel;
    if (summoning > 0) level = level + "+" + Text::number(summoning);
    return player.getName(client) + color + " (" + levelLabel(client) + level + ")";
}

bool isPlayerOptionLater(Client& client, int option, const Player& other) {
    if (!isAttack(client, client.user.options.at(option))) return client.user.secondaryOptions.at(option);
    const Player& self = *client.players.self;
    if (self.team != 0 && other.team != 0) return self.team == other.team;
    return other.combatLevel > self.combatLevel;
}

void addPlayer(Client& client, const Ref<Player>& other, int id, int x, int y) {
    if (other == client.players.self || client.miniMenu.size() >= 400) return;
    const Text name = WHITE + describe(client, *other);
    const Thing player{name, id, x, y};
    if (client.selection.kind == Selection::ITEM) {
        player.addUse(client, A::ITEM_ON_PLAYER);
    } else if (client.selection.kind == Selection::COMPONENT) {
        if (client.selection.isUsableOn(Selection::PLAYERS)) player.addSelected(client, A::COMPONENT_ON_PLAYER);
    } else {
        for (int i = 7; i >= 0; i--) {
            if (client.user.options.at(i) == nullptr) continue;
            player.add(client, client.user.options.at(i), PLAYER_ACTIONS[i] + (isPlayerOptionLater(client, i, *other) ? A::LATER : 0), client.user.cursors.at(i));
        }
    }
    for (Entry& entry : client.miniMenu.entries) {
        if (entry.action != A::WALK) continue;
        entry.name = name;
        break;
    }
}

int sizeOf(Client&, const Npc& npc) { return npc.type->size; }
int sizeOf(Client& client, const Player& player) { return player.getSize(client); }

// The tiles that someone who isn't walking stands on, in fine units
struct Place {
    int x, y, size;

    template <typename Person>
    Place(Client& client, const Person& person) : x(person.xFine + 64 - sizeOf(client, person) * 64), y(person.yFine + 64 - sizeOf(client, person) * 64), size(sizeOf(client, person)) {}

    bool contains(const Place& other) const {
        return other.x >= x && other.y >= y && other.size <= size - ((other.x - x) >> 7) && other.size <= size - ((other.y - y) >> 7);
    }
};

// Whoever stands on the same tiles is listed as well, as they can't be told apart.
template <typename Person>
void addOthersAt(Client& client, const Person& person, int x, int y) {
    const Place place(client, person);
    const PathingEntity* const self = &person;
    for (int i = 0; i < client.npcs.size; i++) {
        const int id = client.npcs.ids[i];
        const Ref<Npc> npc = client.npcs.npcs.at(id);
        if (npc != nullptr && npc.get() != self && place.contains(Place(client, *npc))) addNpc(client, npc->type, id, x, y);
    }
    for (int i = 0; i < client.players.size; i++) {
        const int id = client.players.ids[i];
        const Ref<Player> player = client.players.players.at(id);
        if (player != nullptr && player.get() != self && place.contains(Place(client, *player))) addPlayer(client, player, id, x, y);
    }
}

bool isAtMiddle(const PathingEntity& person, int size) {
    const int middle = (size & 1) == 0 ? 0 : 64;
    return (person.xFine & 127) == middle && (person.yFine & 127) == middle;
}

void addLoc(Client& client, int64_t key, int id, int x, int y) {
    const Ref<LocType> original = client.locTypes.get(id);
    const Ref<LocType> shown = original->variants ? original->getVariant(client) : original;
    if (shown == nullptr) return;
    const LocType& type = *shown;
    const Thing loc{LOC_COLOR + type.name, key, x, y};
    if (client.selection.kind == Selection::ITEM) {
        loc.addUse(client, A::ITEM_ON_LOC);
    } else if (client.selection.kind == Selection::COMPONENT) {
        if (client.selection.isUsableOn(Selection::LOCS, type.params)) loc.addSelected(client, A::COMPONENT_ON_LOC);
    } else {
        for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
            if (type.ops.at(i) != nullptr) loc.add(client, type.ops.at(i), LOC_ACTIONS[i], cursorOf(type, i));
        }
        Thing{loc.name, type.id, x, y}.add(client, LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_LOC, client.miniMenu.examineCursor);
    }
}

void addGroundItems(Client& client, int x, int y) {
    const GroundItems::Items& items = client.groundItems.at(client.user.plane, x, y);
    for (auto each = items.rbegin(); each != items.rend(); ++each) {
        const int id = (*each)->obj;
        const ObjType& type = *client.objTypes.get(id);
        const Thing item{ITEM_COLOR + type.name, id, x, y};
        if (client.selection.kind == Selection::ITEM) {
            item.addUse(client, A::ITEM_ON_GROUND_ITEM);
        } else if (client.selection.kind == Selection::COMPONENT) {
            if (client.selection.isUsableOn(Selection::GROUND_ITEMS, type.params)) item.addSelected(client, A::COMPONENT_ON_GROUND_ITEM);
        } else {
            for (int i = 4; i >= 0 && !type.ops.empty(); i--) {
                if (type.ops.at(i) != nullptr) item.add(client, type.ops.at(i), GROUND_ITEM_ACTIONS[i], cursorOf(type, i));
            }
            item.add(client, LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_GROUND_ITEM, client.miniMenu.examineCursor);
        }
    }
}

// Where the mouse is on the ground is only found out if this is chosen.
void addGround(Client& client, int x, int y) {
    if (client.selection.kind == Selection::ITEM) return;
    if (client.selection.kind == Selection::COMPONENT && client.selection.isUsableOn(Selection::TILES)) {
        if (client.interfaces.getComponent(client.selection.componentId, client.selection.childId) == nullptr) client.selection.cancel();
        else client.miniMenu.add(Entry(client.selection.verb, " ->", A::COMPONENT_ON_TILE, 0, x, y, client.selection.cursor));
        return;
    }
    if (client.game == 1) client.miniMenu.add(Entry(LocalizedText::of(Phrase::FACEHERE), "", A::FACE_TILE, 0, x, y));
    client.miniMenu.add(Entry(client.miniMenu.walkText, "", A::WALK, 0, x, y));
}

// ---- In interfaces ----

void addButton(Client& client, const Component& c) {
    enum Button { NONE, PLAIN, SELECTABLE, CLOSE, TOGGLE, SET_VALUE, CONTINUE };  // of the older interfaces
    const auto add = [&](const Text& op, int action, int child) { client.miniMenu.add(Entry(op, "", action, 0, child, c.id)); };
    switch (c.older->buttonType) {
    case PLAIN: add(c.older->option, A::BUTTON, 0); break;
    case CLOSE: add(LocalizedText::of(Phrase::CLOSE), A::CLOSE, 0); break;
    case TOGGLE: add(c.older->option, A::TOGGLE, 0); break;
    case SET_VALUE: add(c.older->option, A::SET_VALUE, 0); break;
    case CONTINUE:
        if (client.interfaces.waitingComponent == nullptr) add(c.older->option, A::CONTINUE, -1);
        break;
    case SELECTABLE: {
        if (client.selection.kind == Selection::COMPONENT) break;
        const Text verb = client.selection.verbOf(c);
        if (verb != nullptr) client.miniMenu.add(Entry(verb, "<col=00ff00>" + c.use->name, A::USE_COMPONENT, 0, -1, c.id));
        break;
    }
    default: break;
    }
}

void addItem(Client& client, const Component& c, const ServerActiveProperties& properties, int slot) {
    const ObjType& type = *client.objTypes.get(c.items->objTypes.at(slot) - 1);
    const Thing item{ITEM_COLOR + type.name, type.id, slot, c.id};
    const bool hasOptions = properties.isObjOpsEnabled();
    if (client.selection.kind == Selection::ITEM && hasOptions) {
        if (client.selection.inventoryId != c.id || client.selection.itemSlot != slot) item.addUse(client, A::ITEM_ON_ITEM);
    } else if (client.selection.kind == Selection::COMPONENT && hasOptions) {
        if (client.selection.isUsableOn(Selection::ITEMS, type.params)) item.addSelected(client, A::COMPONENT_ON_ITEM);
    } else {
        if (hasOptions) item.addOptions(client, type.iops, ITEM_ACTIONS, 3, 4);
        if (properties.isObjUseEnabled()) item.add(client, LocalizedText::of(Phrase::USE), A::USE_ITEM, client.miniMenu.useCursor);
        if (hasOptions) item.addOptions(client, type.iops, ITEM_ACTIONS, 0, 2);
        item.addOptions(client, c.items->options, INVENTORY_ACTIONS, 0, 4);
        item.add(client, LocalizedText::of(Phrase::EXAMINE), A::EXAMINE_ITEM, client.miniMenu.examineCursor);
    }
}

void addInventory(Client& client, const Component& c, const ServerActiveProperties& properties, int mouseX, int mouseY) {
    for (int slot = 0; slot < c.baseWidth * c.baseHeight; slot++) {
        const Component::Point corner = c.slotPosition(slot);
        if (mouseX < corner.x || mouseX >= corner.x + 32 || mouseY < corner.y || mouseY >= corner.y + 32) continue;
        client.heldItem.hovered = const_cast<Component*>(&c);
        client.heldItem.hoveredSlot = slot;
        if (c.items->objTypes.at(slot) > 0) addItem(client, c, properties, slot);
    }
}

void addOptions(Client& client, const Component& c, const ServerActiveProperties& properties, int first, int last, int action) {
    for (int i = last; i >= first; i--) {
        if (!properties.isButtonEnabled(i) && !c.scripts.has(ScriptCalls::OPTION_CLICK)) continue;  // getOp has none then
        const Text op = client.interfaces.getOp(c, i);
        if (op == nullptr) continue;
        const int cursor = !c.handling->opCursors.empty() && i < c.handling->opCursors.length() ? c.handling->opCursors.at(i) : -1;
        client.miniMenu.add(Entry(op, c.handling->optionBase, action, i + 1, c.childId, c.id, cursor));
    }
}

} // namespace

void MenuEntries::addComponent(Client& client, const Component& c, int mouseX, int mouseY) {
    const ServerActiveProperties properties = client.interfaces.getServerActiveProperties(c);
    addButton(client, c);
    if (c.type == Component::INVENTORY) addInventory(client, c, properties, mouseX, mouseY);
    if (!c.isNewer) return;
    if (client.selection.kind == Selection::COMPONENT) {
        if (!properties.isUseTarget() || !client.selection.isUsableOn(Selection::COMPONENTS)) return;
        client.miniMenu.add(Entry(client.selection.verb, client.selection.name + ONTO + c.handling->optionBase, A::COMPONENT_ON_COMPONENT, 0, c.childId, c.id, client.selection.cursor));
        return;
    }
    addOptions(client, c, properties, 5, 9, A::LATER_OPTION);
    const Text verb = client.selection.verbOf(c);
    if (verb != nullptr) client.miniMenu.add(Entry(verb, c.handling->optionBase, A::USE_COMPONENT, 0, c.childId, c.id));
    addOptions(client, c, properties, 0, 4, A::OPTION);
    if (properties.isResumePauseButtonEnabled()) client.miniMenu.add(Entry(LocalizedText::of(Phrase::CONTINUE), "", A::CONTINUE, 0, c.childId, c.id));
}

void MenuEntries::addScene(Client& client, int x, int y, int width, int height, int mouseX, int mouseY) {
    const int left = client.rasteriser.screenLowerX, right = client.rasteriser.screenUpperX, top = client.rasteriser.screenLowerY, bottom = client.rasteriser.screenUpperY;
    addGround(client, left + divide((mouseX - x) * (right - left), width), top + divide((mouseY - y) * (bottom - top), height));

    enum Kind { PLAYER, NPC, LOC, GROUND_ITEMS };
    int64_t last = -1;
    for (const int64_t key : client.picks.keys) {
        if (key == last) continue;
        last = key;
        const int tileX = (int)key & 127, tileY = (int)key >> 7 & 127, id = (int)(key >> 32) & 0x7FFFFFFF;
        switch ((int)key >> 29 & 3) {
        case PLAYER: {
            const Ref<Player> player = client.players.players.at(id);
            if (isAtMiddle(*player, 1)) addOthersAt(client, *player, tileX, tileY);
            addPlayer(client, player, id, tileX, tileY);
            break;
        }
        case NPC: {
            const Ref<Npc> npc = client.npcs.npcs.at(id);
            if (isAtMiddle(*npc, npc->type->size)) addOthersAt(client, *npc, tileX, tileY);
            addNpc(client, npc->type, id, tileX, tileY);
            break;
        }
        case LOC:
            if (client.scene.hasKey(client.user.plane, tileX, tileY, key)) addLoc(client, key, id, tileX, tileY);
            break;
        case GROUND_ITEMS: addGroundItems(client, tileX, tileY); break;
        }
    }
}

} // namespace rt4
