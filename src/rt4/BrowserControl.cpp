// JavaScript and returns null, and so does the port).
#include "rt4/BrowserControl.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

BrowserControl::BrowserControl() {
}

BrowserControl::~BrowserControl() {
}

Ref<jvm::JObject> BrowserControl::call(jvm::String method, Ref<jext::java_applet_Applet> applet) {
    return Ref<jvm::JObject>();
}

Ref<jvm::JObject> BrowserControl::call(Ref<jext::java_applet_Applet> applet, jvm::String method, JArray<Ref<jvm::JObject>> args) {
    return Ref<jvm::JObject>();
}

void BrowserControl::eval(Ref<jext::java_applet_Applet> applet, jvm::String script) {
}

} // namespace rt4
