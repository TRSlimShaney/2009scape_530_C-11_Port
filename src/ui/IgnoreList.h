#ifndef RT4_IGNORELIST_H
#define RT4_IGNORELIST_H

#include <cstdint>
#include <vector>

#include "core/Text.h"

namespace rt4 {

// Players whose messages the user doesn't want. Keys are names, too: see Text::toBase37.
class IgnoreList {
public:
    struct Ignored {
        int64_t key;
        Text name;
    };
    static std::vector<Ignored> all;

    static bool contains(const Text& name);
    static bool contains(int64_t key);
    static void add(int64_t key);
    static void remove(int64_t key);
};

} // namespace rt4

#endif
