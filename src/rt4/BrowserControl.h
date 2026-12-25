#ifndef RT4_BROWSERCONTROL_H
#define RT4_BROWSERCONTROL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class BrowserControl : public jvm::JObject {
public:
    BrowserControl();
    virtual ~BrowserControl();

    static Ref<jvm::JObject> call(jvm::String method, Ref<jext::java_applet_Applet> applet);
    static Ref<jvm::JObject> call(Ref<jext::java_applet_Applet> applet, jvm::String method, JArray<Ref<jvm::JObject>> args);
    static void eval(Ref<jext::java_applet_Applet> applet, jvm::String script);
};

} // namespace rt4

#endif
