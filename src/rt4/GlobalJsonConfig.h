// rt4/GlobalJsonConfig.java -> C++11. Hand-ported.
#ifndef RT4_GLOBALJSONCONFIG_H
#define RT4_GLOBALJSONCONFIG_H

#include "jvm/jvm.h"

namespace rt4 {

class GlobalJsonConfig : public jvm::JObject {  // Java class
public:
    static jvm::Ref<GlobalJsonConfig> instance;
    jvm::String ip_management;
    jvm::String ip_address;
    jint world{};
    jint server_port{};
    jint wl_port{};
    jint js5_port{};
    jboolean mouseWheelZoom{};
    jvm::String pluginsFolder = "plugins";
    jvm::String smaa;  // this port's own: off, low, medium, high, ultra (platform/Smaa.h)

    GlobalJsonConfig();
    virtual ~GlobalJsonConfig();

    static void load(jvm::String path);
};

} // namespace rt4

#endif
