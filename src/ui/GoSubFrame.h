#ifndef RT4_GOSUBFRAME_H
#define RT4_GOSUBFRAME_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class ClientScript;

class GoSubFrame : public jvm::JObject {
public:
    JArray<int> intLocals;
    JArray<Text> stringLocals;
    Ref<ClientScript> script;
    int pc = -1;

    GoSubFrame();
    virtual ~GoSubFrame();
};

} // namespace rt4

#endif
