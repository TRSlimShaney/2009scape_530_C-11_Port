// rt4/BrowserControl.java -> C++11. Hand-ported (reviewed: this fork's BrowserControl calls no
// JavaScript and returns null, and so does the port).
#include "rt4/BrowserControl.h"

#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

// ---- BrowserControl --------------------------------------------------------

BrowserControl::BrowserControl() {
}

BrowserControl::~BrowserControl() {
}

// client!gh.a (Ljava/lang/String;BLjava/applet/Applet;)Ljava/lang/Object;
jvm::Ref<jvm::JObject> BrowserControl::call(jvm::String method, jvm::Ref<jext::java_applet_Applet> applet) {
    return jvm::Ref<jvm::JObject>();
}

// client!gh.a (Ljava/applet/Applet;Ljava/lang/String;[Ljava/lang/Object;B)Ljava/lang/Object;
jvm::Ref<jvm::JObject> BrowserControl::call(jvm::Ref<jext::java_applet_Applet> applet, jvm::String method, jvm::JArray<jvm::Ref<jvm::JObject> > args) {
    return jvm::Ref<jvm::JObject>();
}

// client!gh.a (Ljava/applet/Applet;ZLjava/lang/String;)V
void BrowserControl::eval(jvm::Ref<jext::java_applet_Applet> applet, jvm::String script) {
}


} // namespace rt4
