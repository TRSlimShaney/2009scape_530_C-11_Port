// A script to run, and what happened that it is for: scripts can ask for these.
#ifndef RT4_HOOKREQUEST_H
#define RT4_HOOKREQUEST_H

#include "core/Object.h"
#include "core/Text.h"
#include "script/ScriptValue.h"
#include "ui/Component.h"

namespace rt4 {

struct HookRequest {
    ScriptCall arguments;
    Ref<Component> source;  // whose script it is
    Ref<Component> target;  // what that was dropped on
    int mouseX, mouseY;     // from the source's corner; or how far the wheel was turned
    int keyCode = 0, keyChar = 0;
    int op = 0;             // the option chosen, from 1
    Text opBase;            // and for what

    HookRequest(const Ref<Component>& source, const ScriptCall& arguments, int mouseX = 0, int mouseY = 0)
        : arguments(arguments), source(source), mouseX(mouseX), mouseY(mouseY) {}
};

} // namespace rt4

#endif
