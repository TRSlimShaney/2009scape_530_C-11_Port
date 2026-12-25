#ifndef RT4_HOOKREQUEST_H
#define RT4_HOOKREQUEST_H

#include "jvm/jvm.h"
#include "core/Node.h"

namespace rt4 {

class Component;
class JagString;

class HookRequest : public Node {
public:
    Ref<Component> target;
    Ref<JagString> opBase;
    int mouseY{};
    int keyChar{};
    int keyCode{};
    int op{};
    bool cancelOnMouseExit{};
    int mouseX{};
    JArray<Ref<jvm::JObject>> arguments;
    Ref<Component> source;

    HookRequest();
    virtual ~HookRequest();
};

} // namespace rt4

#endif
