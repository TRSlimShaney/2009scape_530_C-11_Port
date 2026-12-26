// The instructions about components: making them, how they look, what they do, and asking.
#include <algorithm>

#include "config/ObjType.h"
#include "config/ObjTypeList.h"
#include "config/ServerActiveProperties.h"
#include "core/HashTable.h"
#include "script/ScriptRun.h"
#include "script/ScriptValue.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/DelayedStateChange.h"
#include "ui/InterfaceList.h"
#include "ui/InterfaceLayout.h"
#include "world/Player.h"
#include "world/PlayerAppearance.h"
#include "world/PlayerList.h"

namespace rt4 {

namespace {

typedef const Ref<Component>& C;

// The server's changes to the same thing wait a little. It only knows components of the cache.
void tell(C c, DelayedStateChange::Kind kind) {
    if (c->createdComponentId == -1) DelayedStateChange::fromClient(kind, c->id);
}

void redraw(C c, DelayedStateChange::Kind kind) {
    InterfaceList::redraw(*c);
    tell(c, kind);
}

// Its place or size is another one.
void moved(C c) {
    InterfaceList::redraw(*c);
    InterfaceLayout::fit(*c);
}
void resized(C c) {
    moved(c);
    if (c->type == 0) InterfaceLayout::fitContents(*c, false);
}

int clamp(int value, int least, int most) { return value < least ? least : value > most ? most : value; }

// ---- Making and finding ------------------------------------------------------------------------

void create(ScriptRun& s) {
    const int* const n = s.numbers(3);
    const int parentId = n[0], type = n[1], index = n[2];
    if (type == 0) throw jvm::RuntimeException();
    const Ref<Component> parent = InterfaceList::getComponent(parentId);
    if (parent->createdComponents == nullptr) parent->createdComponents = Array<Ref<Component>>(index + 1);
    if (index >= parent->createdComponents.length()) {
        const Array<Ref<Component>> more(index + 1);
        std::copy(parent->createdComponents.begin(), parent->createdComponents.end(), more.begin());
        parent->createdComponents = more;
    }
    if (index > 0 && parent->createdComponents[index - 1] == nullptr) throw jvm::RuntimeException("Gap at:" + std::to_string(index - 1));
    const Ref<Component> created = makeRef<Component>();
    created->if3 = true;
    created->createdComponentId = index;
    created->overlayer = created->id = parent->id;
    created->type = type;
    parent->createdComponents[index] = created;
    s.active() = created;
    InterfaceList::redraw(*parent);
}

void remove(ScriptRun& s) {
    const Ref<Component> c = s.active();
    if (c->createdComponentId == -1) throw jvm::RuntimeException("Tried to cc_delete static active-component!");
    const Ref<Component> parent = InterfaceList::getComponent(c->id);
    parent->createdComponents[c->createdComponentId] = nullptr;
    InterfaceList::redraw(*parent);
}

void choose(ScriptRun& s, C found) {
    s.pushFlag(found != nullptr);
    if (found != nullptr) s.active() = found;
}

void isOpenIn(ScriptRun& s) {  // that interface, in that component
    const int* const n = s.numbers(2);
    const Ref<ComponentPointer> open = InterfaceList::openInterfaces->get(n[0]);
    s.pushFlag(open != nullptr && open->interfaceId == n[1]);
}

const ScriptInstruction FINDING[] = {
    {100, create},
    {101, remove},
    {102, [](ScriptRun& s) {  // remove all of them
        const Ref<Component> parent = InterfaceList::getComponent(s.number());
        parent->createdComponents = nullptr;
        InterfaceList::redraw(*parent);
    }},
    {200, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        const Ref<Component> found = InterfaceList::getComponent(n[0], n[1]);
        choose(s, n[1] == -1 ? Ref<Component>() : found);
    }},
    {201, [](ScriptRun& s) { choose(s, InterfaceList::getComponent(s.number())); }},
    {1702, [](ScriptRun& s) { s.push(s.active()->createdComponentId); }},
    {2702, [](ScriptRun& s) { s.pushFlag(InterfaceList::openInterfaces->get(s.number()) != nullptr); }},
    {2703, [](ScriptRun& s) {  // the first number free for a component that is made in it
        const Ref<Component> parent = InterfaceList::getComponent(s.number());
        if (parent->createdComponents == nullptr) return s.push(0);
        const Array<Ref<Component>>& all = parent->createdComponents;
        s.push((int)(std::find(all.begin(), all.end(), nullptr) - all.begin()));
    }},
    {2704, isOpenIn},
    {2705, isOpenIn},
};

// ---- What they look like -----------------------------------------------------------------------

// Sets a number or a flag of the component.
template <int Component::* FIELD> void setNumber(ScriptRun& s, C c) {
    (*c).*FIELD = s.number();
    InterfaceList::redraw(*c);
}
template <bool Component::* FIELD> void setFlag(ScriptRun& s, C c) {
    (*c).*FIELD = s.flag();
    InterfaceList::redraw(*c);
}

void setPlace(ScriptRun& s, C c) {
    const int* const n = s.numbers(4);
    c->baseX = n[0];
    c->baseY = n[1];
    c->xMode = (int8_t)clamp(n[2], 0, 5);
    c->yMode = (int8_t)clamp(n[3], 0, 5);
    moved(c);
    tell(c, DelayedStateChange::POSITION);
}

void setSize(ScriptRun& s, C c) {
    const int* const n = s.numbers(4);
    c->baseWidth = n[0];
    c->baseHeight = n[1];
    c->modelViewportWidth = 0;
    c->modelViewportHeight = 0;
    c->dynamicWidthValue = (int8_t)clamp(n[2], 0, 4);
    c->dynamicHeightValue = (int8_t)clamp(n[3], 0, 4);
    resized(c);
}

int scrolledTo(int wanted, int most) { return std::max(std::min(wanted, most), 0); }

void setModel(C c, int type, int id) {
    c->modelType = type;
    c->modelId = id;
    redraw(c, DelayedStateChange::MODEL);
}

void setItem(ScriptRun& s, C c) {
    const bool isWithoutNumber = s.opcode() == 1205;
    const int* const n = s.numbers(2);
    InterfaceList::redraw(*c);
    tell(c, DelayedStateChange::OBJECT);
    tell(c, DelayedStateChange::VIEW);
    tell(c, DelayedStateChange::MODEL_OFFSET);
    c->objId = n[0];
    if (n[0] == -1) {
        c->modelId = -1;
        c->modelType = 1;
        return;
    }
    c->objCount = n[1];
    const Ref<ObjType> type = ObjTypeList::get(n[0]);
    c->modelXOffset = type->xOffset2D;
    c->modelZOffset = type->yOffset2D;
    c->modelXAngle = type->xAngle2D;
    c->modelYAngle = type->yAngle2D;
    c->modelYOffset = type->zAngle2D;
    c->modelZoom = type->zoom2d;
    const int width = c->modelViewportWidth > 0 ? c->modelViewportWidth : c->baseWidth;
    if (width > 0) c->modelZoom = c->modelZoom * 32 / width;
    c->objDrawText = !isWithoutNumber;
}

const ComponentInstruction LOOKS[] = {
    {1000, setPlace},
    {1001, setSize},
    {1003, [](ScriptRun& s, C c) {
        const bool isHidden = s.flag();
        if (isHidden != c->hidden) {
            c->hidden = isHidden;
            InterfaceList::redraw(*c);
        }
        tell(c, DelayedStateChange::HIDDEN);
    }},
    {1004, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->aspectWidth = n[0];
        c->aspectHeight = n[1];
        resized(c);
    }},
    {1005, [](ScriptRun& s, C c) { c->noClickThrough = s.flag(); }},
    {1100, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->scrollX = scrolledTo(n[0], c->scrollMaxH - c->width);
        c->scrollY = scrolledTo(n[1], c->scrollMaxV - c->height);
        redraw(c, DelayedStateChange::SCROLL);
    }},
    {1101, [](ScriptRun& s, C c) {
        c->color = s.number();
        redraw(c, DelayedStateChange::COLOR);
    }},
    {1102, setFlag<&Component::filled>},
    {1103, setNumber<&Component::alpha>},
    {1104, setNumber<&Component::lineWidth>},
    {1105, setNumber<&Component::spriteId>},
    {1106, setNumber<&Component::angle2d>},
    {1107, setFlag<&Component::spriteTiling>},
    {1108, [](ScriptRun& s, C c) { setModel(c, 1, s.number()); }},
    {1109, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(6);
        c->modelXOffset = n[0];
        c->modelZOffset = n[1];
        c->modelXAngle = n[2];
        c->modelYAngle = n[3];
        c->modelYOffset = n[4];
        c->modelZoom = n[5];
        redraw(c, DelayedStateChange::VIEW);
        tell(c, DelayedStateChange::MODEL_OFFSET);
    }},
    {1110, [](ScriptRun& s, C c) {
        const int animation = s.number();
        if (c->modelSeqId != animation) {
            c->modelSeqId = animation;
            c->seqFrame = 0;
            c->seqCycle = 0;
            c->seqNextFrame = 1;
            InterfaceList::redraw(*c);
        }
        tell(c, DelayedStateChange::ANIMATION);
    }},
    {1111, setFlag<&Component::modelOrtho>},
    {1112, [](ScriptRun& s, C c) {
        const Text text = s.text();
        if (text != c->text) {
            c->text = text;
            InterfaceList::redraw(*c);
        }
        tell(c, DelayedStateChange::TEXT);
    }},
    {1113, setNumber<&Component::font>},
    {1114, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(3);
        c->halign = n[0];
        c->valign = n[1];
        c->vpadding = n[2];
        InterfaceList::redraw(*c);
    }},
    {1115, setFlag<&Component::shadowed>},
    {1116, setNumber<&Component::outlineThickness>},
    {1117, setNumber<&Component::shadowColor>},
    {1118, setFlag<&Component::vFlip>},
    {1119, setFlag<&Component::hFlip>},
    {1120, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->scrollMaxH = n[0];
        c->scrollMaxV = n[1];
        InterfaceList::redraw(*c);
        if (c->type == 0) InterfaceLayout::fitContents(*c, false);
    }},
    {1121, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->modelViewAngle = (int16_t)n[0];
        c->modelNearClip = (int16_t)n[1];
        InterfaceList::redraw(*c);
    }},
    {1122, setFlag<&Component::hasAlpha>},
    {1123, [](ScriptRun& s, C c) {
        c->modelZoom = s.number();
        redraw(c, DelayedStateChange::VIEW);
    }},
    {1200, setItem},
    {1201, [](ScriptRun& s, C c) { setModel(c, 2, s.number()); }},  // an NPC's head
    {1202, [](ScriptRun&, C c) { setModel(c, 3, PlayerList::self->appearance->getAppearanceHash()); }},  // the user's own
    {1204, [](ScriptRun& s, C c) { setModel(c, 5, s.number()); }},  // a player
    {1205, setItem},
};

// ---- What they do ------------------------------------------------------------------------------

const ComponentInstruction DEEDS[] = {
    {1300, [](ScriptRun& s, C c) {
        const int option = s.number() - 1;
        const Text name = s.text();
        if (option >= 0 && option <= 9) c->setOp(name, option);
    }},
    {1301, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->dragParentId = n[0];
        c->dragParentChild = n[1];
    }},
    {1302, [](ScriptRun& s, C c) { c->dragRenderBehavior = s.flag(); }},
    {1303, [](ScriptRun& s, C c) { c->dragDeadzone = s.number(); }},
    {1304, [](ScriptRun& s, C c) { c->dragDeadtime = s.number(); }},
    {1305, [](ScriptRun& s, C c) { c->optionBase = s.text(); }},
    {1306, [](ScriptRun& s, C c) { c->optionCircumfix = s.text(); }},
    {1307, [](ScriptRun&, C c) { c->ops = nullptr; }},
    {1308, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->targetCursor = n[0];
        c->defaultTargetCursor = n[1];
    }},
    {1309, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        if (n[0] >= 1 && n[0] <= 10) c->setOpCursor(n[0] - 1, n[1]);
    }},
};

// The scripts that a component runs when something happens, and for some, what has to change.
struct Hook {
    int opcode;
    ScriptCall Component::* script;
    Array<int> Component::* triggers;
};
const Hook HOOKS[] = {
    {1400, &Component::onClickRepeat, nullptr},
    {1401, &Component::onHold, nullptr},
    {1402, &Component::onRelease, nullptr},
    {1403, &Component::onMouseOver, nullptr},
    {1404, &Component::onMouseLeave, nullptr},
    {1405, &Component::onDragStart, nullptr},
    {1406, &Component::onUseWith, nullptr},
    {1407, &Component::onVarpTransmit, &Component::varpTriggers},
    {1408, &Component::onTimer, nullptr},
    {1409, &Component::onOptionClick, nullptr},
    {1410, &Component::onDragRelease, nullptr},
    {1411, &Component::onDrag, nullptr},
    {1412, &Component::onMouseRepeat, nullptr},
    {1414, &Component::onInvTransmit, &Component::inventoryTriggers},
    {1415, &Component::onStatTransmit, &Component::statTriggers},
    {1416, &Component::onUse, nullptr},
    {1417, &Component::onScroll, nullptr},
    {1418, &Component::onMsg, nullptr},
    {1419, &Component::onKey, nullptr},
    {1420, &Component::onFriendTransmit, nullptr},
    {1421, &Component::onClanTransmit, nullptr},
    {1422, &Component::onMiscTransmit, nullptr},
    {1423, &Component::onDialogAbort, nullptr},
    {1424, &Component::onWidgetsOpenClose, nullptr},
    {1425, &Component::onStockTransmit, nullptr},
    {1426, &Component::onMinimapUnlock, nullptr},
    {1427, &Component::onResize, nullptr},
    {1428, &Component::onVarcTransmit, &Component::varcTriggers},
    {1429, &Component::onVarcstrTransmit, &Component::varcstrTriggers},
};

// A text says of what kinds the arguments are, a letter each: s for a text. With a Y at its end,
// numbers follow of what has to change. Script -1 stands for none.
void setHook(ScriptRun& s, C c) {
    Text kinds = s.text();
    Array<int> triggers;
    if (kinds.length() > 0 && kinds.charAt(kinds.length() - 1) == 'Y') {
        const int count = s.number();
        if (count > 0) {
            const int* const n = s.numbers(count);
            triggers = Array<int>(count);
            std::copy(n, n + count, triggers.begin());
        }
        kinds = kinds.substring(0, kinds.length() - 1);
    }
    ScriptCall call(kinds.length() + 1);
    for (int i = kinds.length(); i >= 1; i--) {
        if (kinds.charAt(i - 1) == 's') call[i] = s.text();
        else call[i] = s.number();
    }
    const int script = s.number();
    if (script == -1) call = nullptr;
    else call[0] = script;
    c->hasEventHandlers = true;
    const Hook* const hook = std::find_if(std::begin(HOOKS), std::end(HOOKS), [&](const Hook& one) { return one.opcode == s.opcode(); });
    if (hook == std::end(HOOKS)) return;
    (*c).*hook->script = call;
    if (hook->triggers != nullptr) (*c).*hook->triggers = triggers;
}

// ---- Asking ------------------------------------------------------------------------------------

template <int Component::* FIELD> void getNumber(ScriptRun& s, C c) { s.push((*c).*FIELD); }

const ComponentInstruction QUESTIONS[] = {
    {1500, getNumber<&Component::x>},
    {1501, getNumber<&Component::y>},
    {1502, getNumber<&Component::width>},
    {1503, getNumber<&Component::height>},
    {1504, [](ScriptRun& s, C c) { s.pushFlag(c->hidden); }},
    {1505, getNumber<&Component::overlayer>},
    {1600, getNumber<&Component::scrollX>},
    {1601, getNumber<&Component::scrollY>},
    {1602, [](ScriptRun& s, C c) { s.push(c->text); }},
    {1603, getNumber<&Component::scrollMaxH>},
    {1604, getNumber<&Component::scrollMaxV>},
    {1605, getNumber<&Component::modelZoom>},
    {1606, getNumber<&Component::modelXAngle>},
    {1607, getNumber<&Component::modelYOffset>},
    {1608, getNumber<&Component::modelYAngle>},
    {1609, getNumber<&Component::alpha>},
    {1610, getNumber<&Component::modelXOffset>},
    {1611, getNumber<&Component::modelZOffset>},
    {1612, getNumber<&Component::spriteId>},
    {1700, getNumber<&Component::objId>},
    {1701, [](ScriptRun& s, C c) { s.push(c->objId == -1 ? 0 : c->objCount); }},
    {1800, [](ScriptRun& s, C c) { s.push(InterfaceList::getServerActiveProperties(*c)->getTargetMask()); }},
    {1801, [](ScriptRun& s, C c) {
        const int option = s.number() - 1;
        s.push(c->ops != nullptr && option < c->ops.length() && c->ops[option] != nullptr ? c->ops[option] : Text(""));
    }},
    {1802, [](ScriptRun& s, C c) { s.push(c->optionBase == nullptr ? Text("") : c->optionBase); }},
};

} // namespace

void addComponentInstructions(ScriptInstructions& to) {
    to.add(LOOKS);
    to.add(DEEDS);
    to.add(QUESTIONS);
    for (int opcode = 1400; opcode < 1500; opcode++) to.onComponents.push_back({opcode, setHook});  // most of them unknown, and then without effect
    to.add(FINDING);
}

} // namespace rt4
