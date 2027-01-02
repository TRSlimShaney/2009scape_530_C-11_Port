#include "script/ScriptRun.h"

#include "client/Client.h"
#include <algorithm>
#include <memory>

#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Errors.h"
#include "config/VarcDomain.h"
#include "config/VarpDomain.h"
#include "script/ClientScript.h"
#include "script/ClientScriptList.h"
#include "script/HookRequest.h"
#include "ui/Component.h"
#include "ui/DelayedStateChange.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int ARRAYS = 5, ARRAY_SIZE = 5000;

// Arrays of numbers that scripts share.
struct SharedArray {
    int length = 0;
    int elements[ARRAY_SIZE];

    int& at(int index) {
        if (index < 0 || index >= length) throw Error();
        return elements[index];
    }
};

struct Table {
    struct Entry {
        void (*run)(ScriptRun&);
        void (*onComponent)(ScriptRun&, const Ref<Component>&);
    };
    Entry entries[ScriptInstructions::OPCODES];

    Table() : entries() {
        ScriptInstructions all;
        addFlowInstructions(all);
        addComponentInstructions(all);
        addValueInstructions(all);
        addGameInstructions(all);
        addMapInstructions(all);
        addSettingInstructions(all);
        for (const ScriptInstruction& one : all.all) entries[one.opcode].run = one.run;
        for (const ComponentInstruction& one : all.onComponents) {
            entries[one.opcode].onComponent = one.run;
            entries[one.opcode + 1000].onComponent = one.run;
        }
    }
};

} // namespace

constexpr int ScriptRun::STACK_SIZE;
constexpr int ScriptRun::MOST_CALLS;

struct ScriptStacks::Hidden {
    Ref<Component> activeComponents[2];
    // A script can be run by what another one does; then each has stacks of its own.
    int depth = 0;
    std::vector<std::unique_ptr<ScriptRun::Stacks>> stacks;
    SharedArray arrays[ARRAYS];

    ScriptRun::Stacks& nextStacks() {
        while ((int)stacks.size() <= depth) stacks.emplace_back(new ScriptRun::Stacks());
        return *stacks[depth];
    }
};

ScriptStacks::ScriptStacks() : hidden(new Hidden()) {}
ScriptStacks::~ScriptStacks() = default;

namespace {

SharedArray& sharedArray(Client& client, int index) {
    if (index < 0 || index >= ARRAYS) throwIndexOutOfBounds(index);
    return client.scriptStacks.hidden->arrays[index];
}

} // namespace

ScriptRun::ScriptRun(Client& client, const Ref<ClientScript>& script) : client(client), stacks_(client.scriptStacks.hidden->nextStacks()), numberCount_(0), textCount_(0), opcode_(-1) {
    client.scriptStacks.hidden->depth++;
    at_.script = script;
    at_.instruction = -1;
}

ScriptRun::~ScriptRun() { client.scriptStacks.hidden->depth--; }

int ScriptRun::number() {
    if (numberCount_ < 1) throwIndexOutOfBounds(numberCount_ - 1);
    return stacks_.numbers[--numberCount_];
}

Text ScriptRun::text() {
    if (textCount_ < 1) throwIndexOutOfBounds(textCount_ - 1);
    return stacks_.texts[--textCount_];
}

const int* ScriptRun::numbers(int count) {
    if (count < 0 || count > numberCount_) throwIndexOutOfBounds(numberCount_ - count);
    numberCount_ -= count;
    return stacks_.numbers + numberCount_;
}

const Text* ScriptRun::texts(int count) {
    if (count < 0 || count > textCount_) throwIndexOutOfBounds(textCount_ - count);
    textCount_ -= count;
    return stacks_.texts + textCount_;
}

void ScriptRun::push(int number) {
    if (numberCount_ >= STACK_SIZE) throwIndexOutOfBounds(numberCount_);
    stacks_.numbers[numberCount_++] = number;
}

void ScriptRun::push(const Text& text) {
    if (textCount_ >= STACK_SIZE) throwIndexOutOfBounds(textCount_);
    stacks_.texts[textCount_++] = text;
}

int ScriptRun::operand() const { return at_.script->intOperands.at(at_.instruction); }
const Text& ScriptRun::textOperand() const { return at_.script->texts.at(operand()); }
Ref<Component>& ScriptRun::active() const { return client.scriptStacks.hidden->activeComponents[operand() == 1 ? 0 : 1]; }

void ScriptRun::setArguments(const HookRequest& request) {
    // Some numbers stand for what happened.
    enum { MOUSE_X = -2147483647, MOUSE_Y, COMPONENT, OPTION, CHILD, TARGET, TARGET_CHILD, KEY_CODE, KEY_CHAR };
    int numbers = 0, texts = 0;
    for (int i = 1; i < request.arguments.length(); i++) {
        const ScriptValue& given = request.arguments[i];
        if (given.isText()) {
            textVariable(texts++) = given.text() == "event_opbase" ? request.opBase : given.text();
        } else if (given.isNumber()) {
            int value = given.number;
            switch (value) {
                case MOUSE_X: value = request.mouseX; break;
                case MOUSE_Y: value = request.mouseY; break;
                case COMPONENT: value = request.source == nullptr ? -1 : request.source->id; break;
                case OPTION: value = request.op; break;
                case CHILD: value = request.source == nullptr ? -1 : request.source->childId; break;
                case TARGET: value = request.target == nullptr ? -1 : request.target->id; break;
                case TARGET_CHILD: value = request.target == nullptr ? -1 : request.target->childId; break;
                case KEY_CODE: value = request.keyCode; break;
                case KEY_CHAR: value = request.keyChar; break;
            }
            numberVariable(numbers++) = value;
        }
    }
}

void ScriptRun::step() {
    static const Table table;
    at_.instruction++;
    opcode_ = at_.script->opcodes.at(at_.instruction);
    if (opcode_ < 0 || opcode_ >= ScriptInstructions::OPCODES) throw StateError();
    const Table::Entry& entry = table.entries[opcode_];
    if (entry.run != nullptr) {
        entry.run(*this);
    } else if (entry.onComponent == nullptr) {
        throw StateError();
    } else if (opcode_ < 2000) {
        const Ref<Component> component = active();
        if (component == nullptr) throw NullError("no active component");
        entry.onComponent(*this, component);
    } else {
        opcode_ -= 1000;
        const Ref<Component> component = client.interfaces.getComponent(number());
        if (component == nullptr) throw NullError("no such component");
        entry.onComponent(*this, component);
    }
}

// Not in the original: the instructions that most of a script consists of, without a function for each. It stops before the first one
// of another kind, or that step() would throw for. Returns how many it did.
int ScriptRun::runPlain(int most) {
    const ClientScript& script = *at_.script;
    const uint16_t* const opcodes = script.opcodes.data();
    const int* const operands = script.intOperands.data();
    const int length = std::min(script.opcodes.length(), script.intOperands.length()), variableCount = at_.numbers.length();
    int *const stack = stacks_.numbers, *const variables = at_.numbers.data();
    int last = at_.instruction, count = numberCount_, done = 0;
    const auto isVariable = [variableCount](int index) { return index >= 0 && index < variableCount; };
    for (; done < most; done++) {
        const int now = last + 1;
        if (now < 0 || now >= length) break;
        const int operand = operands[now], opcode = opcodes[now];
        int next = now;
        if (opcode == 0 || opcode == 33) {
            if (count >= STACK_SIZE || (opcode == 33 && !isVariable(operand))) break;
            stack[count++] = opcode == 33 ? variables[operand] : operand;
        } else if (opcode == 34) {
            if (count < 1 || !isVariable(operand)) break;
            variables[operand] = stack[--count];
        } else if (opcode == 6) {
            next += operand;
        } else {
            if (count < 2) break;
            int& first = stack[count - 2];
            const int second = stack[count - 1];
            bool jumps = false;
            if (opcode == 7) jumps = first != second;
            else if (opcode == 8) jumps = first == second;
            else if (opcode == 9) jumps = first < second;
            else if (opcode == 10) jumps = first > second;
            else if (opcode == 31) jumps = first <= second;
            else if (opcode == 32) jumps = first >= second;
            else if (opcode == 4000) first = Wrapping(first) + second;
            else if (opcode == 4001) first = Wrapping(first) - second;
            else break;
            count -= opcode < 4000 ? 2 : 1;
            if (jumps) next += operand;
        }
        last = next;
    }
    at_.instruction = last;
    numberCount_ = count;
    return done;
}

void ScriptRun::run(const HookRequest& request, int mostInstructions) {
    at_.numbers = UniqueArray<int>(at_.script->intLocals);
    at_.texts = UniqueArray<Text>(at_.script->stringLocals);
    setArguments(request);
    const int RETURN = 21;
    for (int done = 0; (done += runPlain(mostInstructions - done)) < mostInstructions; done++) {
        step();
        if (opcode_ == RETURN && !finish()) return;
    }
    throw Error("slow");
}

void ScriptRun::call(int id) {
    Place callee;
    callee.script = client.scripts.get(id);
    if (callee.script == nullptr) throw NullError("no script " + std::to_string(id));
    callee.instruction = -1;
    callee.numbers = UniqueArray<int>(callee.script->intLocals);
    callee.texts = UniqueArray<Text>(callee.script->stringLocals);
    const int numberCount = callee.script->intArgs, textCount = callee.script->stringArgs;
    const int* const given = numbers(numberCount);
    for (int i = 0; i < numberCount; i++) callee.numbers.at(i) = given[i];
    const Text* const givenTexts = texts(textCount);
    for (int i = 0; i < textCount; i++) callee.texts.at(i) = givenTexts[i];
    if ((int)callers_.size() >= MOST_CALLS) throw Error();
    callers_.push_back(std::move(at_));
    at_ = std::move(callee);
}

bool ScriptRun::finish() {
    if (callers_.empty()) return false;
    at_ = std::move(callers_.back());
    callers_.pop_back();
    return true;
}

Text ScriptRun::whereabouts() const {
    Text names = "%0a - in: " + at_.script->name;
    for (int i = (int)callers_.size() - 1; i >= 0; i--) names += "%0a - via: " + callers_[i].script->name;
    return names;
}

// ---- Variables, jumps and calls ----------------------------------------------------------------

namespace {

// Jumps if the last two numbers are so.
template <typename Test> void jumpIf(ScriptRun& s, Test test) {
    const int* const n = s.numbers(2);
    if (test(n[0], n[1])) s.jump(s.operand());
}

const ScriptInstruction FLOW[] = {
    {0, [](ScriptRun& s) { s.push(s.operand()); }},
    {1, [](ScriptRun& s) { s.push(s.client.varps.activeVarps.at(s.operand())); }},
    {2, [](ScriptRun& s) { s.client.varps.setVarp(s.operand(), s.number()); }},
    {3, [](ScriptRun& s) { s.push(s.textOperand()); }},
    {6, [](ScriptRun& s) { s.jump(s.operand()); }},
    {7, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a != b; }); }},
    {8, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a == b; }); }},
    {9, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a < b; }); }},
    {10, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a > b; }); }},
    {21, [](ScriptRun&) {}},  // return: ScriptRun::run sees to it
    {25, [](ScriptRun& s) { s.push(s.client.varps.getVarbit(s.operand())); }},
    {27, [](ScriptRun& s) { s.client.varps.setVarbitClient(s.operand(), s.number()); }},
    {31, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a <= b; }); }},
    {32, [](ScriptRun& s) { jumpIf(s, [](int a, int b) { return a >= b; }); }},
    {33, [](ScriptRun& s) { s.push(s.numberVariable(s.operand())); }},
    {34, [](ScriptRun& s) { s.numberVariable(s.operand()) = s.number(); }},
    {35, [](ScriptRun& s) { s.push(s.textVariable(s.operand())); }},
    {36, [](ScriptRun& s) { s.textVariable(s.operand()) = s.text(); }},
    {37, [](ScriptRun& s) {  // puts texts together
        const int count = s.operand();
        const Text* const parts = s.texts(count);
        Text whole = "";
        for (int i = 0; i < count; i++) whole += parts[i];
        s.push(whole);
    }},
    {38, [](ScriptRun& s) { s.number(); }},
    {39, [](ScriptRun& s) { s.text(); }},
    {40, [](ScriptRun& s) { s.call(s.operand()); }},
    {42, [](ScriptRun& s) { s.push(s.client.varcs.varcs.at(s.operand())); }},
    {43, [](ScriptRun& s) {
        const int id = s.operand();
        s.client.varcs.varcs.at(id) = s.number();
        s.client.stateChanges.fromClient(DelayedStateChange::VARC, id);
    }},
    {44, [](ScriptRun& s) {  // starts a shared array anew
        const int length = s.number();
        const int type = s.operand() & 0xFFFF;
        if (length < 0 || length > ARRAY_SIZE) throw Error();
        SharedArray& array = sharedArray(s.client, s.operand() >> 16);
        array.length = length;
        std::fill(array.elements, array.elements + length, type == 'i' ? 0 : -1);
    }},
    {45, [](ScriptRun& s) { s.push(sharedArray(s.client, s.operand()).at(s.number())); }},
    {46, [](ScriptRun& s) {
        const int* const n = s.numbers(2);
        sharedArray(s.client, s.operand()).at(n[0]) = n[1];
    }},
    {47, [](ScriptRun& s) {
        const Text& value = s.client.varcs.varcstrs.at(s.operand());
        s.push(value == nullptr ? Text("null") : value);
    }},
    {48, [](ScriptRun& s) {
        const int id = s.operand();
        s.client.varcs.varcstrs.at(id) = s.text();
        s.client.stateChanges.fromClient(DelayedStateChange::VARC_STRING, id);
    }},
    {51, [](ScriptRun& s) {  // jumps by a table
        const ClientScript::SwitchTable& table = s.script().switchTables.at(s.operand());
        const auto way = table.find(s.number());
        if (way != table.end()) s.jump(way->second);
    }},
};

} // namespace

void addFlowInstructions(ScriptInstructions& to) { to.add(FLOW); }

} // namespace rt4
