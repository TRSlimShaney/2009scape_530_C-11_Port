#ifndef RT4_BROWSERCONTROL_H
#define RT4_BROWSERCONTROL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

class BrowserControl : public jvm::JObject {
public:
    BrowserControl();
    virtual ~BrowserControl();

    static jvm::Ref<jvm::JObject> call(jvm::String method, jvm::Ref<jext::java_applet_Applet> applet);
    static jvm::Ref<jvm::JObject> call(jvm::Ref<jext::java_applet_Applet> applet, jvm::String method, jvm::JArray<jvm::Ref<jvm::JObject> > args);
    static void eval(jvm::Ref<jext::java_applet_Applet> applet, jvm::String script);
};

} // namespace rt4

#endif
