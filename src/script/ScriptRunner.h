#ifndef RT4_SCRIPTRUNNER_H
#define RT4_SCRIPTRUNNER_H

#include "jvm/jvm.h"

namespace rt4 {

class HookRequest;

class ScriptRunner {
public:
    // Runs a script. What goes wrong is reported, and ends it.
    static void run(const Ref<HookRequest>& request, int mostInstructions = 200000);
};

} // namespace rt4

#endif
