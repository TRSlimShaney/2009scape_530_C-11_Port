#ifndef RT4_GLOBALJSONCONFIG_H
#define RT4_GLOBALJSONCONFIG_H

#include "jvm/jvm.h"

namespace rt4 {

class GlobalJsonConfig : public jvm::JObject {
public:
    static jvm::Ref<GlobalJsonConfig> instance;
    jvm::String ip_management;
    jvm::String ip_address;
    int world{};
    int server_port{};
    int wl_port{};
    int js5_port{};
    bool mouseWheelZoom{};
    jvm::String pluginsFolder = "plugins";
    jvm::String smaa;  // this port's own: off, low, medium, high, ultra (platform/Smaa.h)

    GlobalJsonConfig();
    virtual ~GlobalJsonConfig();

    static void load(jvm::String path);
};

} // namespace rt4

#endif
