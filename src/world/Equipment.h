#ifndef RT4_EQUIPMENT_H
#define RT4_EQUIPMENT_H

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;

class Equipment {
    Client& client_;


public:
    explicit Equipment(Client& client) : client_(client) {}

    UniqueArray<int> objIds;  // of all that can be worn; the server sends the place in this list

    void init();
};

} // namespace rt4

#endif
