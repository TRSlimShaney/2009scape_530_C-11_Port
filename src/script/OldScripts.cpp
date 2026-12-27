#include "script/OldScripts.h"

#include "client/Client.h"
#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/PlayerSkillXpTable.h"
#include "config/VarpDomain.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "net/HostName.h"
#include "net/LoginManager.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "world/Camera.h"
#include "world/Player.h"
#include "world/PlayerList.h"
#include "world/User.h"

namespace rt4 {

namespace {

const int UNLIMITED = 999999999;  // shown as *

class OldScript {
public:
    explicit OldScript(ArrayView<const int> code) : code_(code) {}

    int run() {
        enum { END = 0, SUBTRACT = 15, DIVIDE = 16, MULTIPLY = 17 };
        Wrapping total;
        int how = 0;
        while (!hasFailed_) {
            const int opcode = next();
            if (hasFailed_) break;
            if (opcode == END) return total;
            if (opcode == SUBTRACT || opcode == DIVIDE || opcode == MULTIPLY) {
                how = opcode;
                continue;
            }
            const int number = value(opcode);
            if (how == SUBTRACT) total -= number;
            else if (how == MULTIPLY) total *= number;
            else if (how == DIVIDE) total = number == 0 ? (int)total : divide(total, number);
            else total += number;
            how = 0;
        }
        return -1;
    }

private:
    const ArrayView<const int> code_;
    int position_ = 0;
    bool hasFailed_ = false;

    int fail() {
        hasFailed_ = true;
        return 0;
    }

    int next() { return position_ < code_.length() ? code_.at(position_++) : fail(); }

    int entry(ArrayView<const int> table) {
        const int index = next();
        return index >= 0 && index < table.length() ? table[index] : fail();
    }

    // How many of an item an inventory holds, or if it does.
    int items(bool isAny) {
        const int parent = next();
        const Ref<Component> inventory = theClient().interfaces.getComponent(Wrapping(parent << 16) + next());
        const int item = next();
        if (hasFailed_ || item == -1 || (theClient().objTypes.get(item)->members && !theClient().login.mapMembers)) return 0;
        if (inventory == nullptr || inventory->objTypes.empty()) return fail();
        Wrapping count;
        for (int i = 0; i < inventory->objTypes.length(); i++) {
            if (inventory->objTypes.at(i) != item + 1) continue;
            if (isAny) return UNLIMITED;
            count += inventory->objCounts.at(i);
        }
        return count;
    }

    int value(int opcode) {
        switch (opcode) {
        case 1: return entry(theClient().skills.boostedLevels);
        case 2: return entry(theClient().skills.baseLevels);
        case 3: return entry(theClient().skills.experience);
        case 4: return items(false);
        case 5: return entry(theClient().varps.activeVarps);
        case 6: return PlayerSkillXpTable::experienceFor(entry(theClient().skills.baseLevels) + 1);
        case 7: return (int)(Wrapping(entry(theClient().varps.activeVarps)) * 100) / 46875;
        case 8: return theClient().players.self == nullptr ? fail() : theClient().players.self->combatLevel;
        case 9: {
            int total = 0;
            for (int level : theClient().skills.baseLevels) total += level;
            return total;
        }
        case 10: return items(true);
        case 11: return theClient().user.runEnergy;
        case 12: return theClient().user.weight;
        case 13: {
            const int bits = entry(theClient().varps.activeVarps);
            return bits >> (next() & 31) & 1;
        }
        case 14: return theClient().varps.getVarbit(next());
        case 18: return theClient().players.self == nullptr ? fail() : (theClient().players.self->xFine >> 7) + theClient().camera.originX;
        case 19: return theClient().players.self == nullptr ? fail() : (theClient().players.self->yFine >> 7) + theClient().camera.originY;
        case 20: return next();
        default: return 0;
        }
    }
};

} // namespace

int OldScripts::run(const Component& component, int index) {
    if (component.valueScripts.empty() || index >= component.valueScripts.length()) return -2;
    return OldScript(component.valueScripts.at(index)).run();
}

bool OldScripts::isActive(const Component& component) {
    if (component.comparisons.empty()) return false;
    for (int i = 0; i < component.comparisons.length(); i++) {
        const int value = run(component, i), other = component.comparedWith.at(i);
        bool isMet = false;
        switch (component.comparisons.at(i)) {
        case 2: isMet = value < other; break;
        case 3: isMet = value > other; break;
        case 4: isMet = value != other; break;
        default: isMet = value == other;
        }
        if (!isMet) return false;
    }
    return true;
}

Text OldScripts::fillIn(const Component& component, Text text) {
    if (text.indexOf("%") == -1) return text;
    for (int i = 0; i < 5; i++) {
        const Text mark = "%" + Text::number(i + 1);
        for (int at = text.indexOf(mark); at != -1; at = text.indexOf(mark)) {
            const int value = run(component, i);
            text = text.substring(0, at) + (value >= UNLIMITED ? Text("*") : Text::number(value)) + text.substring(at + 2);
        }
    }
    for (int at = text.indexOf("%dns"); at != -1; at = text.indexOf("%dns")) {
        text = text.substring(0, at) + (theClient().user.lastLogin == nullptr ? Text("") : theClient().user.lastLogin->text()) + text.substring(at + 4);
    }
    return text;
}

} // namespace rt4
