#ifndef RT4_MOUSERECORDER_H
#define RT4_MOUSERECORDER_H

#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class MouseRecorder : public jext::java_lang_Runnable {
public:
    static Ref<MouseRecorder> instance;
    static bool enabled;
    static int mouseRecorderPrevY;
    static int mouseRecorderPrevX;
    bool running = true;
    Ref<Object> lock;  // initializer not ported
    int samples = 0;
    Array<int> y;
    Array<int> x;

    MouseRecorder();
    virtual ~MouseRecorder();

    void run();
};

} // namespace rt4

#endif
