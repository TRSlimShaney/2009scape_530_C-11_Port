// JavaScript and returns null, and so does the port).
#include "rt4/BrowserControl.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

BrowserControl::BrowserControl() {
}

BrowserControl::~BrowserControl() {
}

jvm::Ref<jvm::JObject> BrowserControl::call(jvm::String method, jvm::Ref<jext::java_applet_Applet> applet) {
    return jvm::Ref<jvm::JObject>();
}

jvm::Ref<jvm::JObject> BrowserControl::call(jvm::Ref<jext::java_applet_Applet> applet, jvm::String method, jvm::JArray<jvm::Ref<jvm::JObject> > args) {
    return jvm::Ref<jvm::JObject>();
}

void BrowserControl::eval(jvm::Ref<jext::java_applet_Applet> applet, jvm::String script) {
}

} // namespace rt4
