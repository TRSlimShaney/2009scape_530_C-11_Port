// What the mouse and the keys do in the interfaces, and which of their scripts that and other events run.
#ifndef RT4_UI_INTERFACEINPUT_H
#define RT4_UI_INTERFACEINPUT_H

#include <memory>
#include <vector>

#include "core/Object.h"
#include "script/ScriptValue.h"

namespace rt4 {

class Client;
class Component;

class InterfaceInput {
    Client& client_;

public:
    explicit InterfaceInput(Client& client);
    ~InterfaceInput();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only InterfaceInput.cpp knows

    struct Key { int code, character; };
    std::vector<Key> typed;  // in this cycle

    int mouseX = 0, mouseY = 0;  // where the interfaces take the mouse to be: of a click, that place

    // In interfaces of the older kind:
    Ref<Component> hovered;      // it looks different, or shows another
    Ref<Component> tooltipOf;    // the mouse is over it
    bool isTooltipShown();       // after a while

    enum MapDrag { NOT_DRAGGED, HELD, MOVED };
    MapDrag worldMapDrag = NOT_DRAGGED;

    // Every cycle:
    void begin();       // reads the keys
    void update();      // finds out which scripts are to run
    void runScripts();  // those
    void end();         // redraws what the mouse went to or left

    void addScript(const Ref<Component>& component, const ScriptCall& script);  // to those that are to run
};

} // namespace rt4

#endif
