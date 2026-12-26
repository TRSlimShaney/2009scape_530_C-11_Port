// What the mouse and the keys do in the interfaces, and which of their scripts that and other events run.
#ifndef RT4_UI_INTERFACEINPUT_H
#define RT4_UI_INTERFACEINPUT_H

#include <vector>

#include "core/Object.h"
#include "script/ScriptValue.h"

namespace rt4 {

class Component;

class InterfaceInput {
public:
    struct Key { int code, character; };
    static std::vector<Key> typed;  // in this cycle

    static int mouseX, mouseY;  // where the interfaces take the mouse to be: of a click, that place

    // In interfaces of the older kind:
    static Ref<Component> hovered;      // it looks different, or shows another
    static Ref<Component> tooltipOf;    // the mouse is over it
    static bool isTooltipShown();       // after a while

    enum MapDrag { NOT_DRAGGED, HELD, MOVED };
    static MapDrag worldMapDrag;

    // Every cycle:
    static void begin();       // reads the keys
    static void update();      // finds out which scripts are to run
    static void runScripts();  // those
    static void end();         // redraws what the mouse went to or left

    static void addScript(const Ref<Component>& component, const ScriptCall& script);  // to those that are to run
};

} // namespace rt4

#endif
