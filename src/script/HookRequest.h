#ifndef RT4_HOOKREQUEST_H
#define RT4_HOOKREQUEST_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "script/ScriptValue.h"
#include "core/Node.h"

namespace rt4 {

class Component;

class HookRequest : public Node {
public:
    Ref<Component> target;
    Text opBase;
    int mouseY{};
    int keyChar{};
    int keyCode{};
    int op{};
    bool cancelOnMouseExit{};
    int mouseX{};
    ScriptCall arguments;
    Ref<Component> source;

    HookRequest();
    virtual ~HookRequest();
};

} // namespace rt4

#endif
