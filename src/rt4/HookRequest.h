#ifndef RT4_HOOKREQUEST_H
#define RT4_HOOKREQUEST_H

#include "jvm/jvm.h"
#include "rt4/Node.h"

namespace rt4 {

class Component;
class JagString;

class HookRequest : public Node {
public:
    jvm::Ref<Component> target;
    jvm::Ref<JagString> opBase;
    int mouseY{};
    int keyChar{};
    int keyCode{};
    int op{};
    bool cancelOnMouseExit{};
    int mouseX{};
    jvm::JArray<jvm::Ref<jvm::JObject> > arguments;
    jvm::Ref<Component> source;

    HookRequest();
    virtual ~HookRequest();

};

} // namespace rt4

#endif
