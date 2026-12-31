// The instructions about components: making them, how they look, what they do, and asking.
#include <algorithm>
#include <cstdint>
#include <string>

#include "config/ObjType.h"
#include "client/Client.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "config/ObjTypeList.h"
#include "config/ServerActiveProperties.h"
#include "script/ScriptRun.h"
#include "script/ScriptValue.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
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
void tell(Client& client, C c, DelayedStateChange::Kind kind) {
    if (c->childId == -1) client.stateChanges.fromClient(kind, c->id);
}

void redraw(Client& client, C c, DelayedStateChange::Kind kind) {
    client.interfaces.redraw(*c);
    tell(client, c, kind);
}

// Its place or size is another one.
void moved(Client& client, C c) {
    client.interfaces.redraw(*c);
    InterfaceLayout::fit(client, *c);
}
void resized(Client& client, C c) {
    moved(client, c);
    if (c->type == Component::LAYER) InterfaceLayout::fitContents(client, *c, false);
}

int clamp(int value, int least, int most) { return value < least ? least : value > most ? most : value; }

// ---- Making and finding ------------------------------------------------------------------------

void create(ScriptRun& s) {
    const int* const n = s.numbers(3);
    const int parentId = n[0], type = n[1], index = n[2];
    if (type == 0 || index < 0 || index > 0xFFFF) throw Error();
    Component& parent = s.client.interfaces.needComponent(parentId);
    if (parent.children == nullptr) parent.children = Array<Ref<Component>>(index + 1);
    if (index >= parent.children.length()) {
        const Array<Ref<Component>> more(index + 1);
        std::copy(parent.children.begin(), parent.children.end(), more.begin());
        parent.children = more;
    }
    if (index > 0 && parent.children.at(index - 1) == nullptr) throw Error("Gap at:" + std::to_string(index - 1));
    const Ref<Component> created = makeRef<Component>();
    created->isNewer = true;
    created->childId = index;
    created->layer = created->id = parent.id;
    created->type = type;
    parent.children.at(index) = created;
    s.active() = created;
    s.client.interfaces.redraw(parent);
}

void remove(ScriptRun& s) {
    const Component& c = need(s.active());
    if (c.childId == -1) throw Error("Tried to cc_delete static active-component!");
    Component& parent = s.client.interfaces.needComponent(c.id);
    parent.children.at(c.childId) = nullptr;
    s.client.interfaces.redraw(parent);
}

void choose(ScriptRun& s, C found) {
    s.pushFlag(found != nullptr);
    if (found != nullptr) s.active() = found;
}

void isOpenIn(ScriptRun& s) {  // that interface, in that component
    const int* const n = s.numbers(2);
    const OpenInterface* const open = s.client.interfaces.openInterfaces.get(n[0]);
    s.pushFlag(open != nullptr && open->interfaceId == n[1]);
}

const ScriptInstruction FINDING[] = {
    {100, create},
    {101, remove},
    {102, [](ScriptRun& s) {  // remove all of them
        Component& parent = s.client.interfaces.needComponent(s.number());
        parent.children = nullptr;
        s.client.interfaces.redraw(parent);
    }},
    {200, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        const Ref<Component> found = s.client.interfaces.getComponent(n[0], n[1]);
        choose(s, n[1] == -1 ? Ref<Component>() : found);
    }},
    {201, [](ScriptRun& s) { choose(s, s.client.interfaces.getComponent(s.number())); }},
    {1702, [](ScriptRun& s) { s.push(need(s.active()).childId); }},
    {2702, [](ScriptRun& s) { s.pushFlag(s.client.interfaces.openInterfaces.get(s.number()) != nullptr); }},
    {2703, [](ScriptRun& s) {  // the first number free for a component that is made in it
        Component& parent = s.client.interfaces.needComponent(s.number());
        if (parent.children == nullptr) return s.push(0);
        const Array<Ref<Component>>& all = parent.children;
        s.push((int)(std::find(all.begin(), all.end(), nullptr) - all.begin()));
    }},
    {2704, isOpenIn},
    {2705, isOpenIn},
};

// ---- What they look like -----------------------------------------------------------------------

// Sets a number or a flag of the component.
template <int Component::* FIELD> void setNumber(ScriptRun& s, C c) {
    (*c).*FIELD = s.number();
    s.client.interfaces.redraw(*c);
}
template <int Component::Look::* FIELD> void setLook(ScriptRun& s, C c) {
    c->look.set(FIELD, s.number());
    s.client.interfaces.redraw(*c);
}
template <bool Component::* FIELD> void setFlag(ScriptRun& s, C c) {
    (*c).*FIELD = s.flag();
    s.client.interfaces.redraw(*c);
}

void setPlace(ScriptRun& s, C c) {
    const int* const n = s.numbers(4);
    c->baseX = n[0];
    c->baseY = n[1];
    c->xMode = (int8_t)clamp(n[2], 0, 5);
    c->yMode = (int8_t)clamp(n[3], 0, 5);
    moved(s.client, c);
    tell(s.client, c, DelayedStateChange::POSITION);
}

void setSize(ScriptRun& s, C c) {
    const int* const n = s.numbers(4);
    c->baseWidth = n[0];
    c->baseHeight = n[1];
    c->model.set(&Component::ModelView::viewportWidth, 0);
    c->model.set(&Component::ModelView::viewportHeight, 0);
    c->widthMode = (int8_t)clamp(n[2], 0, 4);
    c->heightMode = (int8_t)clamp(n[3], 0, 4);
    resized(s.client, c);
}

int scrolledTo(int wanted, int most) { return std::max(std::min(wanted, most), 0); }

void setModel(Client& client, C c, int type, int id) {
    c->model.set(&Component::ModelView::kind, type);
    c->model.set(&Component::ModelView::id, id);
    redraw(client, c, DelayedStateChange::MODEL);
}

void setItem(ScriptRun& s, C c) {
    const bool isWithoutNumber = s.opcode() == 1205;
    const int* const n = s.numbers(2);
    s.client.interfaces.redraw(*c);
    tell(s.client, c, DelayedStateChange::OBJECT);
    tell(s.client, c, DelayedStateChange::VIEW);
    tell(s.client, c, DelayedStateChange::MODEL_OFFSET);
    c->objId = n[0];
    if (n[0] == -1) {
        c->model.set(&Component::ModelView::id, -1);
        c->model.set(&Component::ModelView::kind, Component::FROM_CACHE);
        return;
    }
    c->objCount = n[1];
    const Ref<ObjType> type = s.client.objTypes.get(n[0]);
    c->model.set(&Component::ModelView::xOffset, type->xOffset2D);
    c->model.set(&Component::ModelView::zOffset, type->yOffset2D);
    c->model.set(&Component::ModelView::xAngle, type->xAngle2D);
    c->model.set(&Component::ModelView::yAngle, type->yAngle2D);
    c->model.set(&Component::ModelView::yOffset, type->zAngle2D);
    c->model.set(&Component::ModelView::zoom, type->zoom2d);
    const int width = c->model->viewportWidth > 0 ? c->model->viewportWidth : c->baseWidth;
    if (width > 0) c->model.set(&Component::ModelView::zoom, c->model->zoom * 32 / width);
    c->objDrawText = !isWithoutNumber;
}

const ComponentInstruction LOOKS[] = {
    {1000, setPlace},
    {1001, setSize},
    {1003, [](ScriptRun& s, C c) {
        const bool isHidden = s.flag();
        if (isHidden != c->hidden) {
            c->hidden = isHidden;
            s.client.interfaces.redraw(*c);
        }
        tell(s.client, c, DelayedStateChange::HIDDEN);
    }},
    {1004, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->look.set(&Component::Look::aspectWidth, n[0]);
        c->look.set(&Component::Look::aspectHeight, n[1]);
        resized(s.client, c);
    }},
    {1005, [](ScriptRun& s, C c) { c->blocksMouse = s.flag(); }},
    {1100, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->scrollX = scrolledTo(n[0], c->contentWidth - c->width);
        c->scrollY = scrolledTo(n[1], c->contentHeight - c->height);
        redraw(s.client, c, DelayedStateChange::SCROLL);
    }},
    {1101, [](ScriptRun& s, C c) {
        c->color = s.number();
        redraw(s.client, c, DelayedStateChange::COLOR);
    }},
    {1102, setFlag<&Component::filled>},
    {1103, setNumber<&Component::alpha>},
    {1104, setLook<&Component::Look::lineWidth>},
    {1105, setNumber<&Component::spriteId>},
    {1106, setLook<&Component::Look::angle2d>},
    {1107, setFlag<&Component::isTiled>},
    {1108, [](ScriptRun& s, C c) { setModel(s.client, c, 1, s.number()); }},
    {1109, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(6);
        c->model.set(&Component::ModelView::xOffset, n[0]);
        c->model.set(&Component::ModelView::zOffset, n[1]);
        c->model.set(&Component::ModelView::xAngle, n[2]);
        c->model.set(&Component::ModelView::yAngle, n[3]);
        c->model.set(&Component::ModelView::yOffset, n[4]);
        c->model.set(&Component::ModelView::zoom, n[5]);
        redraw(s.client, c, DelayedStateChange::VIEW);
        tell(s.client, c, DelayedStateChange::MODEL_OFFSET);
    }},
    {1110, [](ScriptRun& s, C c) {
        const int animation = s.number();
        if (c->model->seqId != animation) {
            c->model.set(&Component::ModelView::seqId, animation);
            c->model.set(&Component::ModelView::seqFrame, 0);
            c->model.set(&Component::ModelView::seqCycle, 0);
            c->model.set(&Component::ModelView::seqNextFrame, 1);
            s.client.interfaces.redraw(*c);
        }
        tell(s.client, c, DelayedStateChange::ANIMATION);
    }},
    {1111, [](ScriptRun& s, C c) {
        c->model.set(&Component::ModelView::isOrtho, s.flag());
        s.client.interfaces.redraw(*c);
    }},
    {1112, [](ScriptRun& s, C c) {
        const Text text = s.text();
        if (text != c->text) {
            c->text = text;
            s.client.interfaces.redraw(*c);
        }
        tell(s.client, c, DelayedStateChange::TEXT);
    }},
    {1113, setNumber<&Component::font>},
    {1114, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(3);
        c->halign = n[0];
        c->valign = n[1];
        c->vpadding = n[2];
        s.client.interfaces.redraw(*c);
    }},
    {1115, setFlag<&Component::shadowed>},
    {1116, setLook<&Component::Look::outlineThickness>},
    {1117, setLook<&Component::Look::shadowColor>},
    {1118, setFlag<&Component::vFlip>},
    {1119, setFlag<&Component::hFlip>},
    {1120, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->contentWidth = n[0];
        c->contentHeight = n[1];
        s.client.interfaces.redraw(*c);
        if (c->type == Component::LAYER) InterfaceLayout::fitContents(s.client, *c, false);
    }},
    {1121, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->model.set(&Component::ModelView::viewAngle, (int16_t)n[0]);
        c->model.set(&Component::ModelView::nearClip, (int16_t)n[1]);
        s.client.interfaces.redraw(*c);
    }},
    {1122, setFlag<&Component::hasAlpha>},
    {1123, [](ScriptRun& s, C c) {
        c->model.set(&Component::ModelView::zoom, s.number());
        redraw(s.client, c, DelayedStateChange::VIEW);
    }},
    {1200, setItem},
    {1201, [](ScriptRun& s, C c) { setModel(s.client, c, 2, s.number()); }},  // an NPC's head
    {1202, [](ScriptRun& s, C c) { setModel(s.client, c, 3, s.client.players.self->appearance->getAppearanceHash(s.client)); }},  // the user's own
    {1204, [](ScriptRun& s, C c) { setModel(s.client, c, 5, s.number()); }},  // a player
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
        c->handling.set(&Component::Handling::dragParentId, n[0]);
        c->handling.set(&Component::Handling::dragParentChild, n[1]);
    }},
    {1302, [](ScriptRun& s, C c) { c->handling.set(&Component::Handling::dragRenderBehavior, s.flag()); }},
    {1303, [](ScriptRun& s, C c) { c->handling.set(&Component::Handling::dragDeadzone, s.number()); }},
    {1304, [](ScriptRun& s, C c) { c->handling.set(&Component::Handling::dragDeadtime, s.number()); }},
    {1305, [](ScriptRun& s, C c) { c->handling.set(&Component::Handling::optionBase, s.text()); }},
    {1306, [](ScriptRun& s, C c) { c->use.set(&Component::Use::verb, s.text()); }},
    {1307, [](ScriptRun&, C c) { c->ops.clear(); }},
    {1308, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        c->use.set(&Component::Use::cursor, n[0]);
        c->use.set(&Component::Use::defaultCursor, n[1]);
    }},
    {1309, [](ScriptRun& s, C c) {
        const int* const n = s.numbers(2);
        if (n[0] >= 1 && n[0] <= 10) c->setOpCursor(n[0] - 1, n[1]);
    }},
};

// The scripts that a component runs when something happens, and for some, what has to change.
struct Hook {
    int opcode;
    ScriptCalls::Event event;
    UniqueArray<int> Component::Changes::* triggers;
};
const Hook HOOKS[] = {
    {1400, ScriptCalls::CLICK_REPEAT, nullptr},
    {1401, ScriptCalls::HOLD, nullptr},
    {1402, ScriptCalls::RELEASE, nullptr},
    {1403, ScriptCalls::MOUSE_OVER, nullptr},
    {1404, ScriptCalls::MOUSE_LEAVE, nullptr},
    {1405, ScriptCalls::DRAG_START, nullptr},
    {1406, ScriptCalls::USE_WITH, nullptr},
    {1407, ScriptCalls::VARP_TRANSMIT, &Component::Changes::varpTriggers},
    {1408, ScriptCalls::TIMER, nullptr},
    {1409, ScriptCalls::OPTION_CLICK, nullptr},
    {1410, ScriptCalls::DRAG_RELEASE, nullptr},
    {1411, ScriptCalls::DRAG, nullptr},
    {1412, ScriptCalls::MOUSE_REPEAT, nullptr},
    {1414, ScriptCalls::INV_TRANSMIT, &Component::Changes::inventoryTriggers},
    {1415, ScriptCalls::STAT_TRANSMIT, &Component::Changes::statTriggers},
    {1416, ScriptCalls::USE, nullptr},
    {1417, ScriptCalls::SCROLL, nullptr},
    {1418, ScriptCalls::MSG, nullptr},
    {1419, ScriptCalls::KEY, nullptr},
    {1420, ScriptCalls::FRIEND_TRANSMIT, nullptr},
    {1421, ScriptCalls::CLAN_TRANSMIT, nullptr},
    {1422, ScriptCalls::MISC_TRANSMIT, nullptr},
    {1423, ScriptCalls::DIALOG_ABORT, nullptr},
    {1424, ScriptCalls::WIDGETS_OPEN_CLOSE, nullptr},
    {1425, ScriptCalls::STOCK_TRANSMIT, nullptr},
    {1426, ScriptCalls::MINIMAP_UNLOCK, nullptr},
    {1427, ScriptCalls::RESIZE, nullptr},
    {1428, ScriptCalls::VARC_TRANSMIT, &Component::Changes::varcTriggers},
    {1429, ScriptCalls::VARCSTR_TRANSMIT, &Component::Changes::varcstrTriggers},
};

// A text says of what kinds the arguments are, a letter each: s for a text. With a Y at its end,
// numbers follow of what has to change. Script -1 stands for none.
void setHook(ScriptRun& s, C c) {
    Text kinds = s.text();
    UniqueArray<int> triggers;
    if (kinds.length() > 0 && kinds.charAt(kinds.length() - 1) == 'Y') {
        const int count = s.number();
        if (count > 0) {
            const int* const n = s.numbers(count);
            triggers = UniqueArray<int>(count);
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
    c->hasScripts = true;
    const Hook* const hook = std::find_if(std::begin(HOOKS), std::end(HOOKS), [&](const Hook& one) { return one.opcode == s.opcode(); });
    if (hook == std::end(HOOKS)) return;
    c->scripts.set(hook->event, call);
    if (hook->triggers != nullptr && !(triggers.empty() && ((*c->changes).*hook->triggers).empty())) c->changes.edit().*hook->triggers = std::move(triggers);
}

// ---- Asking ------------------------------------------------------------------------------------

template <int Component::* FIELD> void getNumber(ScriptRun& s, C c) { s.push((*c).*FIELD); }

const ComponentInstruction QUESTIONS[] = {
    {1500, getNumber<&Component::x>},
    {1501, getNumber<&Component::y>},
    {1502, getNumber<&Component::width>},
    {1503, getNumber<&Component::height>},
    {1504, [](ScriptRun& s, C c) { s.pushFlag(c->hidden); }},
    {1505, getNumber<&Component::layer>},
    {1600, getNumber<&Component::scrollX>},
    {1601, getNumber<&Component::scrollY>},
    {1602, [](ScriptRun& s, C c) { s.push(c->text); }},
    {1603, getNumber<&Component::contentWidth>},
    {1604, getNumber<&Component::contentHeight>},
    {1605, [](ScriptRun& s, C c) { s.push(c->model->zoom); }},
    {1606, [](ScriptRun& s, C c) { s.push(c->model->xAngle); }},
    {1607, [](ScriptRun& s, C c) { s.push(c->model->yOffset); }},
    {1608, [](ScriptRun& s, C c) { s.push(c->model->yAngle); }},
    {1609, getNumber<&Component::alpha>},
    {1610, [](ScriptRun& s, C c) { s.push(c->model->xOffset); }},
    {1611, [](ScriptRun& s, C c) { s.push(c->model->zOffset); }},
    {1612, getNumber<&Component::spriteId>},
    {1700, getNumber<&Component::objId>},
    {1701, [](ScriptRun& s, C c) { s.push(c->objId == -1 ? 0 : c->objCount); }},
    {1800, [](ScriptRun& s, C c) { s.push(s.client.interfaces.getServerActiveProperties(*c).getTargetMask()); }},
    {1801, [](ScriptRun& s, C c) {
        const int option = s.number() - 1;
        s.push(!c->ops.empty() && option < c->ops.length() && c->ops.at(option) != nullptr ? c->ops.at(option) : Text(""));
    }},
    {1802, [](ScriptRun& s, C c) { s.push(c->handling->optionBase == nullptr ? Text("") : c->handling->optionBase); }},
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
