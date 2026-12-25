#include "rt4/MouseWheel.h"

#include "rt4/JavaMouseWheel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

int MouseWheel::wheelRotation = 0;

MouseWheel::MouseWheel() {
}

MouseWheel::~MouseWheel() {
}

Ref<MouseWheel> MouseWheel::create() {
    try {
        return jnew<JavaMouseWheel>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

} // namespace rt4
