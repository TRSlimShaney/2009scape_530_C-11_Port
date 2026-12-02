// rt4/MouseRecorder.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MouseRecorder.h"

#include "rt4/Mouse.h"
#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MouseRecorder ---------------------------------------------------------

jvm::Ref<MouseRecorder> MouseRecorder::instance;
jboolean MouseRecorder::enabled = false;
jint MouseRecorder::mouseRecorderPrevY = 0;
jint MouseRecorder::mouseRecorderPrevX = 0;

MouseRecorder::MouseRecorder() {
    this->y = jvm::JArray<jint>(500);  // field initializer
    this->x = jvm::JArray<jint>(500);  // field initializer
    RT4_NOT_PORTED("MouseRecorder.<init>()");
    /* Java field initializers (run after super(), before the body):
    lock = new Object();
    */
}

MouseRecorder::~MouseRecorder() {
}

// client!jd.run ()V
void MouseRecorder::run() {
    RT4_NOT_PORTED("MouseRecorder.run()");
    /* Java:
    {
        while (this.running) {
            Object lock = this.lock;
            synchronized (this.lock) {
                if (this.samples < 500) {
                    this.x[this.samples] = Mouse.lastMouseX;
                    this.y[this.samples] = Mouse.lastMouseY;
                    this.samples++;
                }
            }
            ThreadUtils.sleep(50L);
        }
    }
    */
}


} // namespace rt4
