#ifndef RT4_MOUSERECORDER_H
#define RT4_MOUSERECORDER_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class MouseRecorder : public jext::java_lang_Runnable {
public:
    static jvm::Ref<MouseRecorder> instance;
    static bool enabled;
    static int mouseRecorderPrevY;
    static int mouseRecorderPrevX;
    bool running = true;
    jvm::Ref<jvm::JObject> lock;  // initializer not ported
    int samples = 0;
    jvm::JArray<int> y;
    jvm::JArray<int> x;

    MouseRecorder();
    virtual ~MouseRecorder();

    void run();
};

} // namespace rt4

#endif
