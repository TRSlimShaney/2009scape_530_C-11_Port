// Not in the original: which addresses are 2009scape's own public servers, by name or by number.
#ifndef RT4_PUBLICSERVER_H
#define RT4_PUBLICSERVER_H

#include <memory>
#include <string>

namespace rt4 {

class PublicServer {
public:
    PublicServer();
    ~PublicServer();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PublicServer.cpp knows

    // Whether it is one, or may be. The first time for an address that doesn't tell by itself, it is looked up in
    // the background with 2009scape's own; it counts as one until that is known, and if it can't be.
    bool is(const std::string& host);

    static bool isName(const std::string& host);   // 2009scape.org, or under it
    static bool isLocal(const std::string& host);  // this computer, or one in the same home
    void forget();                          // what was looked up
};

} // namespace rt4

#endif
