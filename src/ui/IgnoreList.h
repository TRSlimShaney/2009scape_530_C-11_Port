#ifndef RT4_IGNORELIST_H
#define RT4_IGNORELIST_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

class Client;

// Players whose messages the user doesn't want. Keys are names, too: see Text::toBase37.
class IgnoreList {
    Client& client_;


public:
    explicit IgnoreList(Client& client) : client_(client) {}

    struct Ignored {
        int64_t key;
        Text name;
    };
    std::vector<Ignored> all;

    bool contains(const Text& name);
    bool contains(int64_t key);
    void add(int64_t key);
    void remove(int64_t key);
};

} // namespace rt4

#endif
