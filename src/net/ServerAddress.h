#ifndef RT4_SERVERADDRESS_H
#define RT4_SERVERADDRESS_H

#include <string>

namespace rt4 {

struct ServerAddress {
    std::string host;
    int port, defaultPort, alternatePort;

    void switchPort() { port = port == defaultPort ? alternatePort : defaultPort; }
};

} // namespace rt4

#endif
