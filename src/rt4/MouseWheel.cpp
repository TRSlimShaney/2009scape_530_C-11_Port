// rt4/MouseWheel.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
#include "rt4/MouseWheel.h"

#include "rt4/JavaMouseWheel.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- MouseWheel ------------------------------------------------------------

jint MouseWheel::wheelRotation = 0;

MouseWheel::MouseWheel() {
}

MouseWheel::~MouseWheel() {
}

// client!dh.a (B)Lclient!uc;
jvm::Ref<MouseWheel> MouseWheel::create() {
    try {
        return jvm::jnew<JavaMouseWheel>();
    } catch (const jvm::Throwable&) {
        return nullptr;
    }
}


} // namespace rt4
