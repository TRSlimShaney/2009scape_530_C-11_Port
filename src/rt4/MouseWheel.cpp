#include "rt4/MouseWheel.h"

#include "rt4/JavaMouseWheel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

int MouseWheel::wheelRotation = 0;

MouseWheel::MouseWheel() {
}

MouseWheel::~MouseWheel() {
}

jvm::Ref<MouseWheel> MouseWheel::create() {
    try {
        return jvm::jnew<JavaMouseWheel>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}

} // namespace rt4
