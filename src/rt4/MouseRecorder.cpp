#include "rt4/MouseRecorder.h"

#include "rt4/Mouse.h"
#include "rt4/ThreadUtils.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

jvm::Ref<MouseRecorder> MouseRecorder::instance;
bool MouseRecorder::enabled = false;
int MouseRecorder::mouseRecorderPrevY = 0;
int MouseRecorder::mouseRecorderPrevX = 0;

MouseRecorder::MouseRecorder() {
    lock = jvm::jnew<jvm::JObject>();
    y = jvm::JArray<int>(500);
    x = jvm::JArray<int>(500);
}

MouseRecorder::~MouseRecorder() {
}

void MouseRecorder::run() {
    while (running) {
        jvm::Ref<jvm::JObject> lock = this->lock;
        {
            JSYNCHRONIZED(jvm::monitorOf(this->lock));
            if (samples < 500) {
                x[samples] = Mouse::lastMouseX;
                y[samples] = Mouse::lastMouseY;
                samples++;
            }
        }
        ThreadUtils::sleep(INT64_C(50));
    }
}

} // namespace rt4
