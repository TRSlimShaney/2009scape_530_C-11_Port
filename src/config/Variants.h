#ifndef RT4_VARIANTS_H
#define RT4_VARIANTS_H

#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class Buffer;

// The NPCs or objects of the scenery that one can turn into. The server chooses with a varbit or a varp.
struct Variants {
    UniqueArray<int> ids;  // for each value, then the one for all others; -1: it isn't there at all. Null without variants.
    int varbit = -1;
    int varp = -1;

    explicit operator bool() const { return !ids.empty(); }
    void decode(Buffer& buffer, bool hasOther);
    int current(Client& client) const;
};

} // namespace rt4

#endif
