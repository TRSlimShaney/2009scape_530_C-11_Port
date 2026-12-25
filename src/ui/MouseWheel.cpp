#include "ui/MouseWheel.h"

#include "ui/JavaMouseWheel.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

int MouseWheel::wheelRotation = 0;

MouseWheel::MouseWheel() {
}

MouseWheel::~MouseWheel() {
}

Ref<MouseWheel> MouseWheel::create() {
    try {
        return makeRef<JavaMouseWheel>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

} // namespace rt4
