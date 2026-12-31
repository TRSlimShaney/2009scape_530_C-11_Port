#include "ui/SmaaMenu.h"

#include "client/Client.h"
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <utility>
#include <vector>
#include "cache/Js5.h"
#include "client/GameShell.h"
#include "config/EnumType.h"
#include "config/Preferences.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "core/Text.h"
#include "graphics/GlRenderer.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"

namespace rt4 {

constexpr int SmaaMenu::OP_SET;
constexpr int SmaaMenu::OP_GET;
constexpr int SmaaMenu::OP_SUPPORTED;

namespace {

const int PRESETS = 5;
const int ROW = 15;                              // a list's height per entry
const int LIST = PRESETS * ROW;                  // the entries' height; their frame has 2 more

const int OP_PUSH_INT = 0, OP_RETURN = 21, OP_LOAD_INT = 33, OP_STORE_INT = 34, OP_GOSUB = 40;
const int OP_GET_MSAA = 6116, OP_MSAA_SUPPORTED = 6121;

const int MSAA_NAMES = 1583;                     // enum: None, 2x, 4x
const int ROW_AT_MOUSE = 1345;                   // script (list, mouse y): the entry clicked
const int CLOSE_OTHERS = 1146;                   // script (opened button): 742's other lists closed

const int OWN = 0x5AA00000;                      // our enum, and our scripts by menu
const int OWN_NAMES = OWN;
enum { REFRESH = 1, REFRESH_BOTH = 2, SELECT = 3 };

struct Menu {
    int interfaceId;
    int fileCount;      // the interface's components, all of them
    int refresh;        // script: fills in the Anti-aliasing control
    int refreshLength;
    int refreshAll;     // script that calls it
    int afterSelect;    // script to run after a choice, or -1
    int select;         // the Anti-aliasing list's own, replaced in the copy
    int button, frame, list;
    std::vector<int> copied;
};

const Menu MENUS[2] = {
    {742, 97, 1118, 60, 1845, 1845, 1145, 53, 54, 55, {52, 53, 54, 55}},
    // 81 holds the control: its label, the button's picture (75-77), the button and the list
    {744, 434, 1359, 51, 1174, -1, 1213, 78, 79, 80, {81, 74, 75, 76, 77, 78, 79, 80}},
};

int ownScript(const Menu& m, int which) { return OWN + m.interfaceId * 16 + which; }

// The copy's component for one of the Anti-aliasing control's; -1 for any other.
int copyOf(const Menu& m, int file) {
    for (size_t i = 0; i < m.copied.size(); i++)
        if (m.copied[i] == file) return m.fileCount + (int)i;
    return -1;
}

typedef std::vector<std::pair<int, int>> Code;  // opcode, int operand

Ref<ClientScript> assemble(int intLocals, int intArgs, const Code& code) {
    Ref<ClientScript> s = makeRef<ClientScript>();
    s->intLocals = intLocals;
    s->intArgs = intArgs;
    const int n = (int)code.size();
    s->opcodes = UniqueArray<int>(n);
    s->intOperands = UniqueArray<int>(n);
    s->stringOperands = UniqueArray<Text>(n);
    for (int i = 0; i < n; i++) {
        s->opcodes.at(i) = code.at((size_t)i).first;
        s->intOperands.at(i) = code.at((size_t)i).second;
    }
    return s;
}

// Component constants of the Anti-aliasing control become the copy's; how many there were.
int retarget(const Menu& m, ClientScript& s) {
    int changed = 0;
    for (int i = 0; i < s.opcodes.length(); i++) {
        if (s.opcodes.at(i) != OP_PUSH_INT || (s.intOperands.at(i) >> 16) != m.interfaceId) continue;
        int to = copyOf(m, s.intOperands.at(i) & 0xFFFF);
        if (to == -1) continue;
        s.intOperands.at(i) = (m.interfaceId << 16) + to;
        changed++;
    }
    return changed;
}

Ref<ClientScript> refreshScript(Client& client, const Menu& m) {
    Ref<ClientScript> s = client.scripts.decode(m.refresh);
    if (s == nullptr || s->opcodes.length() != m.refreshLength || s->intArgs != 0 || s->stringArgs != 0) return nullptr;
    int changed = 0;
    for (int i = 0; i < s->opcodes.length(); i++) {
        if (s->opcodes.at(i) == OP_MSAA_SUPPORTED) {
            s->opcodes.at(i) = SmaaMenu::OP_SUPPORTED;
            changed++;
        } else if (s->opcodes.at(i) == OP_GET_MSAA) {
            // the names, the setting and the last one's number, pushed one after another
            if (i < 1 || i + 1 >= s->opcodes.length() || s->opcodes.at(i - 1) != OP_PUSH_INT || s->intOperands.at(i - 1) != MSAA_NAMES
                || s->opcodes.at(i + 1) != OP_PUSH_INT || s->intOperands.at(i + 1) != 2) return nullptr;
            s->opcodes.at(i) = SmaaMenu::OP_GET;
            s->intOperands.at(i - 1) = OWN_NAMES;
            s->intOperands.at(i + 1) = PRESETS - 1;
            changed++;
        }
    }
    if (changed != 2 || retarget(m, *s) < 9) return nullptr;
    return s;
}

// Where a script calls another, if it does so once; -1.
int callSite(const ClientScript& s, int callee) {
    int at = -1;
    for (int i = 0; i < s.opcodes.length(); i++) {
        if (s.opcodes.at(i) != OP_GOSUB || s.intOperands.at(i) != callee) continue;
        if (at != -1) return -1;
        at = i;
    }
    return at;
}

// CLOSE_OTHERS starts with the Anti-aliasing list's turn: if it isn't the one opened, close it.
const int TURN = 10;

bool closesOthers(const Menu& m, const ClientScript& s) {
    const int base = m.interfaceId << 16;
    const int want[TURN][2] = {{OP_LOAD_INT, 0}, {OP_PUSH_INT, base + m.button}, {7, 1}, {6, 6}, {OP_PUSH_INT, base + m.button},
                                {OP_PUSH_INT, base + m.frame}, {OP_PUSH_INT, base + m.list}, {OP_PUSH_INT, -1}, {OP_PUSH_INT, 2}, {OP_GOSUB, 1349}};
    if (s.opcodes.length() < TURN) return false;
    for (int i = 0; i < TURN; i++)
        if (s.opcodes.at(i) != want[i][0] || s.intOperands.at(i) != want[i][1]) return false;
    return true;
}

// Whether the cache's screen is the one described by m. Kept once it is: until the archives are
// here the answer is no.
bool known(Client& client, const Menu& m) {
    bool& y = client.smaaMenu.isKnown[&m - MENUS];
    if (y) return true;
    if (!client.interfaces.interfaceProvider->isGroupReady(m.interfaceId) || client.interfaces.interfaceProvider->getGroupCapacity(m.interfaceId) != m.fileCount) return false;
    Ref<ClientScript> all = client.scripts.decode(m.refreshAll);
    if (all == nullptr || callSite(*all, m.refresh) == -1 || refreshScript(client, m) == nullptr) return false;
    Ref<ClientScript> row = client.scripts.decode(ROW_AT_MOUSE);
    if (row == nullptr || row->intArgs != 2 || row->stringArgs != 0) return false;
    if (m.interfaceId == 742) {
        Ref<ClientScript> close = client.scripts.decode(CLOSE_OTHERS);
        if (close == nullptr || !closesOthers(m, *close)) return false;
    }
    return y = true;
}

} // namespace

SmaaMenu::SmaaMenu(Client& client) : client_(client) {}

void SmaaMenu::set(platform::Smaa::Preset preset) {
    platform::Smaa::setPreset(preset);
    client_.preferences.smaa = (int)preset;
    client_.preferences.write();
}

bool SmaaMenu::supported() { return client_.gl.enabled && platform::Smaa::supported(); }

void SmaaMenu::addComponents(int interfaceId) {
    if (!enabled) return;
    for (const Menu& m : MENUS) {
        if (m.interfaceId != interfaceId || !known(client_, m)) continue;
        std::vector<Ref<Component>> copies;
        for (int file : m.copied) {
            Array<int8_t> data = client_.interfaces.interfaceProvider->fetchFile(interfaceId, file);
            if (data == nullptr || data[0] != -1) return;
            Ref<Component> c = makeRef<Component>();
            c->id = (interfaceId << 16) + copyOf(m, file);
            Buffer in(data);
            c->decodeNewer(in);
            copies.push_back(c);
        }
        auto copy = [&](int file) -> Component& { return *copies[(size_t)(copyOf(m, file) - m.fileCount)]; };
        // the list's choice goes to our script
        int handlers = 0;
        Component& list = copy(m.list);
        for (ScriptCalls::Event event : {ScriptCalls::CLICK_REPEAT, ScriptCalls::DRAG, ScriptCalls::HOLD, ScriptCalls::RELEASE, ScriptCalls::MOUSE_OVER,
                                         ScriptCalls::MOUSE_REPEAT, ScriptCalls::MOUSE_LEAVE, ScriptCalls::DRAG_START, ScriptCalls::DRAG_RELEASE, ScriptCalls::OPTION_CLICK}) {
            const ScriptCall h = list.scripts.get(event);
            if (h == nullptr || h.length() == 0) continue;
            if (h[0].number != m.select) continue;
            h[0] = ownScript(m, SELECT);
            handlers++;
        }
        if (handlers != 1) return;

        copy(interfaceId == 742 ? 52 : 74).text = "SMAA";
        // Five entries don't fit below either control, so the list opens upwards.
        Component& button = copy(m.button);
        if (interfaceId == 742) {
            // the next row down, which is free
            copy(52).baseY += 17;
            button.baseY += 17;
        } else {
            // the last column's third place, which is free, in a taller holder with room for the list
            const int room = LIST - ROW;
            Component& holder = copy(81);
            holder.layer = (interfaceId << 16) + 95;
            holder.baseY -= room;
            holder.baseHeight += room;
            for (int file : m.copied) {
                if (file == 81) continue;
                copy(file).layer = holder.id;
                copy(file).baseY += room;
            }
        }
        copy(m.frame).baseHeight = LIST + 2;
        copy(m.frame).baseY = button.baseY + 1 - (LIST + 2);
        list.baseHeight = LIST;
        list.baseY = copy(m.frame).baseY + 1;

        Array<Ref<Component>> own = client_.interfaces.components.at(interfaceId);
        Array<Ref<Component>> all(m.fileCount + (int)copies.size());
        for (int i = 0; i < m.fileCount; i++) all[i] = own.at(i);
        for (size_t i = 0; i < copies.size(); i++) all[m.fileCount + (int)i] = copies[i];
        client_.interfaces.components.at(interfaceId) = all;
        return;
    }
}

Ref<ClientScript> SmaaMenu::script(int id, const Ref<ClientScript>& cached) {
    if (!enabled) return cached;
    for (const Menu& m : MENUS) {
        if (id == ownScript(m, REFRESH)) return refreshScript(client_, m);
        if (id == ownScript(m, REFRESH_BOTH)) return assemble(0, 0, {{OP_GOSUB, m.refresh}, {OP_GOSUB, ownScript(m, REFRESH)}, {OP_RETURN, 0}});
        if (id == ownScript(m, SELECT)) {
            // (list, mouse y)
            Code code = {{OP_LOAD_INT, 0}, {OP_LOAD_INT, 1}, {OP_GOSUB, ROW_AT_MOUSE}, {OP_STORE_INT, 2}, {OP_LOAD_INT, 2}, {OP_SET, 0}};
            if (m.afterSelect != -1) code.push_back({OP_GOSUB, m.afterSelect});
            code.push_back({OP_RETURN, 0});
            return assemble(3, 2, code);
        }
        if (cached == nullptr) continue;
        if (id == m.refreshAll && known(client_, m)) {
            int at = callSite(*cached, m.refresh);
            if (at != -1) cached->intOperands.at(at) = ownScript(m, REFRESH_BOTH);
        } else if (id == CLOSE_OTHERS && m.interfaceId == 742 && known(client_, m) && closesOthers(m, *cached)) {
            // jumps are relative, so our list's turn can go in front
            Code code;
            for (int i = 0; i < TURN; i++) code.push_back({cached->opcodes.at(i), cached->intOperands.at(i)});
            Ref<ClientScript> turn = assemble(0, 0, code);
            retarget(m, *turn);
            const int n = cached->opcodes.length();
            UniqueArray<int> opcodes(TURN + n), ints(TURN + n);
            UniqueArray<Text> strings(TURN + n);
            for (int i = 0; i < TURN + n; i++) {
                opcodes.at(i) = i < TURN ? turn->opcodes.at(i) : cached->opcodes.at(i - TURN);
                ints[i] = i < TURN ? turn->intOperands.at(i) : cached->intOperands.at(i - TURN);
                if (i >= TURN) strings.at(i) = cached->stringOperands.at(i - TURN);
            }
            cached->opcodes = std::move(opcodes);
            cached->intOperands = std::move(ints);
            cached->stringOperands = std::move(strings);
        }
    }
    return cached;
}

Ref<EnumType> SmaaMenu::names(int id) {
    if (id != OWN_NAMES) return nullptr;
    static const char* const text[PRESETS] = {"Off", "Low", "Medium", "High", "Ultra"};
    Ref<EnumType> e = makeRef<EnumType>();
    e->keyType = 'i';
    e->valueType = 's';
    for (int i = 0; i < PRESETS; i++) e->texts[i] = text[i];
    return e;
}

} // namespace rt4
