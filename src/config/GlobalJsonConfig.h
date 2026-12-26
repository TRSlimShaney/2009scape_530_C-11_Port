#ifndef RT4_GLOBALJSONCONFIG_H
#define RT4_GLOBALJSONCONFIG_H

#include <string>

#include "core/Object.h"


namespace rt4 {

class GlobalJsonConfig : public Object {
public:
    static Ref<GlobalJsonConfig> instance;
    std::string ip_management;
    std::string ip_address;
    int world{};
    int server_port{};
    int wl_port{};
    int js5_port{};
    bool mouseWheelZoom{};
    std::string pluginsFolder = "plugins";
    std::string smaa;  // this port's own: off, low, medium, high, ultra (platform/Smaa.h)

    GlobalJsonConfig();

    static void load(std::string path);
};

} // namespace rt4

#endif
