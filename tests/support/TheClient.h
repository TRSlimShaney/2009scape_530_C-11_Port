#ifndef RT4_TESTS_THECLIENT_H
#define RT4_TESTS_THECLIENT_H

#include "client/Client.h"
#include "core/Owned.h"

namespace rt4 {

inline Owned<Client>& clientOfTest() {
    static Owned<Client> client;
    return client;
}

// A new one instead of the last
inline void setUpClient() {
    clientOfTest() = nullptr;
    clientOfTest() = makeOwned<Client>();
}

inline Client& theClient() { return *clientOfTest(); }

} // namespace rt4

#endif
