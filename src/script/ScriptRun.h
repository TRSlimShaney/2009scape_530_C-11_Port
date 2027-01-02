// A script of the interfaces while it runs, as the instructions see it, and the instructions
// themselves: a function each, found by the number that the cache's scripts use.
//
// Scripts work on two stacks, one of numbers and one of texts. An instruction takes its arguments
// off them, the last one first, and puts its results on.
#ifndef RT4_SCRIPT_SCRIPTRUN_H
#define RT4_SCRIPT_SCRIPTRUN_H

#include <memory>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class ClientScript;
class Component;
struct HookRequest;

class ScriptRun {
public:    Client& client;


    static constexpr int STACK_SIZE = 1000;
    static constexpr int MOST_CALLS = 50;  // of one script by another, at once

    ScriptRun(Client& client, const Ref<ClientScript>& script);
    ~ScriptRun();
    ScriptRun(const ScriptRun&) = delete;
    ScriptRun& operator=(const ScriptRun&) = delete;

    // Runs it to its end. Throws whatever goes wrong.
    void run(const HookRequest& request, int mostInstructions);
    // The script it's in, and those that called that one.
    Text whereabouts() const;
    const ClientScript& script() const { return *at_.script; }

    // For the instructions:

    int number();                 // takes one off
    bool flag() { return number() == 1; }
    Text text();
    const int* numbers(int count);  // takes some off: the first of them, good until something is put on
    const Text* texts(int count);

    void push(int number);
    void push(bool) = delete;     // (says flag or number)
    void pushFlag(bool flag) { push(flag ? 1 : 0); }
    void push(const Text& text);

    // The instruction's own number or text, from the script.
    int operand() const;
    const Text& textOperand() const;
    int opcode() const { return opcode_; }  // for a component given by number, that of the active one

    // The component that a script works on without saying which. There are two: an instruction's
    // operand chooses. They stay when the script ends.
    Ref<Component>& active() const;

    int& numberVariable(int index) { return at_.numbers.at(index); }
    Text& textVariable(int index) { return at_.texts.at(index); }

    void jump(int instructions) { at_.instruction += instructions; }
    void call(int script);
    bool finish();  // goes back to the script that called; false if there is none

private:
    friend class ScriptStacks;
    struct Stacks {
        int numbers[STACK_SIZE];
        Text texts[STACK_SIZE];
    };
    struct Place {
        Ref<ClientScript> script;
        int instruction;
        UniqueArray<int> numbers;  // its variables
        UniqueArray<Text> texts;
    };

    void setArguments(const HookRequest& request);
    void step();
    int runPlain(int most);

    Stacks& stacks_;
    int numberCount_, textCount_;
    Place at_;
    std::vector<Place> callers_;
    int opcode_;
};

// What instructions do. Those of the second kind work on a component, the active one. Each of them
// is also there under a number 1000 higher, and then takes the component's number off the stack.
struct ScriptInstruction {
    int opcode;
    void (*run)(ScriptRun& s);
};
struct ComponentInstruction {
    int opcode;
    void (*run)(ScriptRun& s, const Ref<Component>& component);
};

struct ScriptInstructions {
    enum { OPCODES = 6800 };

    std::vector<ScriptInstruction> all;
    std::vector<ComponentInstruction> onComponents;

    template <int N> void add(const ScriptInstruction (&some)[N]) { all.insert(all.end(), some, some + N); }
    template <int N> void add(const ComponentInstruction (&some)[N]) { onComponents.insert(onComponents.end(), some, some + N); }
};

void addFlowInstructions(ScriptInstructions& to);       // variables, jumps and calls
void addComponentInstructions(ScriptInstructions& to);
void addValueInstructions(ScriptInstructions& to);      // sums, texts, dates and what the cache knows
void addGameInstructions(ScriptInstructions& to);       // the player, the server, other players
void addMapInstructions(ScriptInstructions& to);        // the world map and the camera
void addSettingInstructions(ScriptInstructions& to);    // settings, the window, logging in

// What scripts share, and the stacks for those that run at the same time
class ScriptStacks {
public:
    ScriptStacks();
    ~ScriptStacks();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
