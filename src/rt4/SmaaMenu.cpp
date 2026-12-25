#include "rt4/SmaaMenu.h"

#include <cstdio>
#include <initializer_list>
#include <utility>
#include <vector>
#include "rt4/Buffer.h"
#include "rt4/ClientScript.h"
#include "rt4/ClientScriptList.h"
#include "rt4/Component.h"
#include "rt4/EnumType.h"
#include "rt4/GameShell.h"
#include "rt4/GlRenderer.h"
#include "rt4/HashTable.h"
#include "rt4/InterfaceList.h"
#include "rt4/JagString.h"
#include "rt4/Js5.h"
#include "rt4/Preferences.h"
#include "rt4/SignLink.h"
#include "rt4/StringNode.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

constexpr jint SmaaMenu::OP_SET;
constexpr jint SmaaMenu::OP_GET;
constexpr jint SmaaMenu::OP_SUPPORTED;
jboolean SmaaMenu::enabled = false;

namespace {

const jint PRESETS = 5;
const jint ROW = 15;                              // a list's height per entry
const jint LIST = PRESETS * ROW;                  // the entries' height; their frame has 2 more

const jint OP_PUSH_INT = 0, OP_RETURN = 21, OP_LOAD_INT = 33, OP_STORE_INT = 34, OP_GOSUB = 40;
const jint OP_GET_MSAA = 6116, OP_MSAA_SUPPORTED = 6121;

const jint MSAA_NAMES = 1583;                     // enum: None, 2x, 4x
const jint ROW_AT_MOUSE = 1345;                   // script (list, mouse y): the entry clicked
const jint CLOSE_OTHERS = 1146;                   // script (opened button): 742's other lists closed

const jint OWN = 0x5AA00000;                      // our enum, and our scripts by menu
const jint OWN_NAMES = OWN;
enum { REFRESH = 1, REFRESH_BOTH = 2, SELECT = 3 };

struct Menu {
    jint interfaceId;
    jint fileCount;      // the interface's components, all of them
    jint refresh;        // script: fills in the Anti-aliasing control
    jint refreshLength;
    jint refreshAll;     // script that calls it
    jint afterSelect;    // script to run after a choice, or -1
    jint select;         // the Anti-aliasing list's own, replaced in the copy
    jint button, frame, list;
    std::vector<jint> copied;
};

const Menu MENUS[2] = {
    {742, 97, 1118, 60, 1845, 1845, 1145, 53, 54, 55, {52, 53, 54, 55}},
    // 81 holds the control: its label, the button's picture (75-77), the button and the list
    {744, 434, 1359, 51, 1174, -1, 1213, 78, 79, 80, {81, 74, 75, 76, 77, 78, 79, 80}},
};

jint ownScript(const Menu& m, jint which) { return OWN + m.interfaceId * 16 + which; }

// The copy's component for one of the Anti-aliasing control's; -1 for any other.
jint copyOf(const Menu& m, jint file) {
    for (size_t i = 0; i < m.copied.size(); i++)
        if (m.copied[i] == file) return m.fileCount + (jint)i;
    return -1;
}

typedef std::vector<std::pair<jint, jint> > Code;  // opcode, int operand

Ref<ClientScript> assemble(jint intLocals, jint intArgs, const Code& code) {
    Ref<ClientScript> s = jnew<ClientScript>();
    s->intLocals = intLocals;
    s->intArgs = intArgs;
    const jint n = (jint)code.size();
    s->opcodes = JArray<jint>(n);
    s->intOperands = JArray<jint>(n);
    s->stringOperands = JArray<Ref<JagString> >(n);
    for (jint i = 0; i < n; i++) {
        s->opcodes[i] = code[(size_t)i].first;
        s->intOperands[i] = code[(size_t)i].second;
    }
    return s;
}

// Component constants of the Anti-aliasing control become the copy's; how many there were.
jint retarget(const Menu& m, ClientScript& s) {
    jint changed = 0;
    for (jint i = 0; i < s.opcodes.length(); i++) {
        if (s.opcodes[i] != OP_PUSH_INT || (s.intOperands[i] >> 16) != m.interfaceId) continue;
        jint to = copyOf(m, s.intOperands[i] & 0xFFFF);
        if (to == -1) continue;
        s.intOperands[i] = (m.interfaceId << 16) + to;
        changed++;
    }
    return changed;
}

Ref<ClientScript> refreshScript(const Menu& m) {
    Ref<ClientScript> s = ClientScriptList::decode(m.refresh);
    if (s == nullptr || s->opcodes.length() != m.refreshLength || s->intArgs != 0 || s->stringArgs != 0) return nullptr;
    jint changed = 0;
    for (jint i = 0; i < s->opcodes.length(); i++) {
        if (s->opcodes[i] == OP_MSAA_SUPPORTED) {
            s->opcodes[i] = SmaaMenu::OP_SUPPORTED;
            changed++;
        } else if (s->opcodes[i] == OP_GET_MSAA) {
            // the names, the setting and the last one's number, pushed one after another
            if (i < 1 || i + 1 >= s->opcodes.length() || s->opcodes[i - 1] != OP_PUSH_INT || s->intOperands[i - 1] != MSAA_NAMES
                || s->opcodes[i + 1] != OP_PUSH_INT || s->intOperands[i + 1] != 2) return nullptr;
            s->opcodes[i] = SmaaMenu::OP_GET;
            s->intOperands[i - 1] = OWN_NAMES;
            s->intOperands[i + 1] = PRESETS - 1;
            changed++;
        }
    }
    if (changed != 2 || retarget(m, *s) < 9) return nullptr;
    return s;
}

// Where a script calls another, if it does so once; -1.
jint callSite(const ClientScript& s, jint callee) {
    jint at = -1;
    for (jint i = 0; i < s.opcodes.length(); i++) {
        if (s.opcodes[i] != OP_GOSUB || s.intOperands[i] != callee) continue;
        if (at != -1) return -1;
        at = i;
    }
    return at;
}

// CLOSE_OTHERS starts with the Anti-aliasing list's turn: if it isn't the one opened, close it.
const jint TURN = 10;

bool closesOthers(const Menu& m, const ClientScript& s) {
    const jint base = m.interfaceId << 16;
    const jint want[TURN][2] = {{OP_LOAD_INT, 0}, {OP_PUSH_INT, base + m.button}, {7, 1}, {6, 6}, {OP_PUSH_INT, base + m.button},
                                {OP_PUSH_INT, base + m.frame}, {OP_PUSH_INT, base + m.list}, {OP_PUSH_INT, -1}, {OP_PUSH_INT, 2}, {OP_GOSUB, 1349}};
    if (s.opcodes.length() < TURN) return false;
    for (jint i = 0; i < TURN; i++)
        if (s.opcodes[i] != want[i][0] || s.intOperands[i] != want[i][1]) return false;
    return true;
}

// Whether the cache's screen is the one described by m. Kept once it is: until the archives are
// here the answer is no.
bool known(const Menu& m) {
    static bool yes[2];
    bool& y = yes[&m - MENUS];
    if (y) return true;
    if (!InterfaceList::interfaceProvider->isGroupReady(m.interfaceId) || InterfaceList::interfaceProvider->getGroupCapacity(m.interfaceId) != m.fileCount) return false;
    Ref<ClientScript> all = ClientScriptList::decode(m.refreshAll);
    if (all == nullptr || callSite(*all, m.refresh) == -1 || refreshScript(m) == nullptr) return false;
    Ref<ClientScript> row = ClientScriptList::decode(ROW_AT_MOUSE);
    if (row == nullptr || row->intArgs != 2 || row->stringArgs != 0) return false;
    if (m.interfaceId == 742) {
        Ref<ClientScript> close = ClientScriptList::decode(CLOSE_OTHERS);
        if (close == nullptr || !closesOthers(m, *close)) return false;
    }
    return y = true;
}

} // namespace

void SmaaMenu::set(platform::Smaa::Preset preset) {
    platform::Smaa::setPreset(preset);
    Preferences::smaa = (jint)preset;
    Preferences::write(GameShell::signLink);
}

jboolean SmaaMenu::supported() { return GlRenderer::enabled && platform::Smaa::supported(GlRenderer::gl); }

void SmaaMenu::addComponents(jint interfaceId) {
    if (!SmaaMenu::enabled) return;
    for (const Menu& m : MENUS) {
        if (m.interfaceId != interfaceId || !known(m)) continue;
        std::vector<Ref<Component> > copies;
        for (jint file : m.copied) {
            JArray<jbyte> data = InterfaceList::interfaceProvider->fetchFile(interfaceId, file);
            if (data == nullptr || data[0] != -1) return;
            Ref<Component> c = jnew<Component>();
            c->id = (interfaceId << 16) + copyOf(m, file);
            c->decodeIf3(jnew<Buffer>(data));
            copies.push_back(c);
        }
        auto copy = [&](jint file) -> Component& { return *copies[(size_t)(copyOf(m, file) - m.fileCount)]; };
        // the list's choice goes to our script
        jint handlers = 0;
        Component& list = copy(m.list);
        for (JArray<Ref<jvm::JObject> >* h : {&list.onClickRepeat, &list.onDrag, &list.onHold, &list.onRelease, &list.onMouseOver,
                                              &list.onMouseRepeat, &list.onMouseLeave, &list.onDragStart, &list.onDragRelease, &list.onOptionClick}) {
            if (*h == nullptr || h->length() == 0) continue;
            Ref<jvm::JInteger> script = jvm::jcast<jvm::JInteger>((*h)[0]);
            if (script->value != m.select) continue;
            (*h)[0] = jvm::boxInt(ownScript(m, SELECT));
            handlers++;
        }
        if (handlers != 1) return;

        copy(interfaceId == 742 ? 52 : 74).text = JagString::parse(jvm::String("SMAA"));
        // Five entries don't fit below either control, so the list opens upwards.
        Component& button = copy(m.button);
        if (interfaceId == 742) {
            // the next row down, which is free
            copy(52).baseY += 17;
            button.baseY += 17;
        } else {
            // the last column's third place, which is free, in a taller holder with room for the list
            const jint room = LIST - ROW;
            Component& holder = copy(81);
            holder.overlayer = (interfaceId << 16) + 95;
            holder.baseY -= room;
            holder.baseHeight += room;
            for (jint file : m.copied) {
                if (file == 81) continue;
                copy(file).overlayer = holder.id;
                copy(file).baseY += room;
            }
        }
        copy(m.frame).baseHeight = LIST + 2;
        copy(m.frame).baseY = button.baseY + 1 - (LIST + 2);
        list.baseHeight = LIST;
        list.baseY = copy(m.frame).baseY + 1;

        JArray<Ref<Component> > own = InterfaceList::components[interfaceId];
        JArray<Ref<Component> > all(m.fileCount + (jint)copies.size());
        for (jint i = 0; i < m.fileCount; i++) all[i] = own[i];
        for (size_t i = 0; i < copies.size(); i++) all[m.fileCount + (jint)i] = copies[i];
        InterfaceList::components[interfaceId] = all;
        return;
    }
}

Ref<ClientScript> SmaaMenu::script(jint id, const Ref<ClientScript>& cached) {
    if (!SmaaMenu::enabled) return cached;
    for (const Menu& m : MENUS) {
        if (id == ownScript(m, REFRESH)) return refreshScript(m);
        if (id == ownScript(m, REFRESH_BOTH)) return assemble(0, 0, {{OP_GOSUB, m.refresh}, {OP_GOSUB, ownScript(m, REFRESH)}, {OP_RETURN, 0}});
        if (id == ownScript(m, SELECT)) {
            // (list, mouse y)
            Code code = {{OP_LOAD_INT, 0}, {OP_LOAD_INT, 1}, {OP_GOSUB, ROW_AT_MOUSE}, {OP_STORE_INT, 2}, {OP_LOAD_INT, 2}, {OP_SET, 0}};
            if (m.afterSelect != -1) code.push_back({OP_GOSUB, m.afterSelect});
            code.push_back({OP_RETURN, 0});
            return assemble(3, 2, code);
        }
        if (cached == nullptr) continue;
        if (id == m.refreshAll && known(m)) {
            jint at = callSite(*cached, m.refresh);
            if (at != -1) cached->intOperands[at] = ownScript(m, REFRESH_BOTH);
        } else if (id == CLOSE_OTHERS && m.interfaceId == 742 && known(m) && closesOthers(m, *cached)) {
            // jumps are relative, so our list's turn can go in front
            Code code;
            for (jint i = 0; i < TURN; i++) code.push_back({cached->opcodes[i], cached->intOperands[i]});
            Ref<ClientScript> turn = assemble(0, 0, code);
            retarget(m, *turn);
            const jint n = cached->opcodes.length();
            JArray<jint> opcodes(TURN + n), ints(TURN + n);
            JArray<Ref<JagString> > strings(TURN + n);
            for (jint i = 0; i < TURN + n; i++) {
                opcodes[i] = i < TURN ? turn->opcodes[i] : cached->opcodes[i - TURN];
                ints[i] = i < TURN ? turn->intOperands[i] : cached->intOperands[i - TURN];
                if (i >= TURN) strings[i] = cached->stringOperands[i - TURN];
            }
            cached->opcodes = opcodes;
            cached->intOperands = ints;
            cached->stringOperands = strings;
        }
    }
    return cached;
}

Ref<EnumType> SmaaMenu::names(jint id) {
    if (id != OWN_NAMES) return nullptr;
    static const char* const text[PRESETS] = {"Off", "Low", "Medium", "High", "Ultra"};
    Ref<EnumType> e = jnew<EnumType>();
    e->keyType = 'i';
    e->valueType = 's';
    e->table = jnew<HashTable>(8);
    for (jint i = 0; i < PRESETS; i++) e->table->put(jnew<StringNode>(JagString::parse(jvm::String(text[i]))), (jlong)i);
    return e;
}

} // namespace rt4
