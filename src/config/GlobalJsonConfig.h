#ifndef RT4_GLOBALJSONCONFIG_H
#define RT4_GLOBALJSONCONFIG_H

#include <string>

#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

// The settings of config.json: which server to connect to.
class GlobalJsonConfig {
public:
    static Owned<GlobalJsonConfig> instance;  // null without the file, or one that is wrong

    std::string ip_management;
    std::string ip_address;
    int world = 0;
    int server_port = 0;  // the game's; the world is added to it
    int wl_port = 0;      // the world list's
    std::string smaa;     // this port's own: off, low, medium, high, ultra (platform/Smaa.h)

    static void load(const std::string& path);
};

} // namespace rt4

#endif
