#ifndef RT4_GOSUBFRAME_H
#define RT4_GOSUBFRAME_H

#include "jvm/jvm.h"

namespace rt4 {

class ClientScript;
class JagString;

class GoSubFrame : public jvm::JObject {
public:
    jvm::JArray<int> intLocals;
    jvm::JArray<jvm::Ref<JagString> > stringLocals;
    jvm::Ref<ClientScript> script;
    int pc = -1;

    GoSubFrame();
    virtual ~GoSubFrame();

};

} // namespace rt4

#endif
