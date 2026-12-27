#ifndef RT4_VARPDOMAIN_H
#define RT4_VARPDOMAIN_H

#include <memory>

#include "config/UpdateLog.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;

// The player's variables, as the server keeps them, and the varbits that are some bits of one.
class VarpDomain {
    Client& client_;

public:
    explicit VarpDomain(Client& client);
    ~VarpDomain();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only VarpDomain.cpp knows

    static const int COUNT = 3500;

    UniqueArray<int> varp = UniqueArray<int>(COUNT);         // what the server said last
    UniqueArray<int> activeVarps = UniqueArray<int>(COUNT);  // what the client goes by
    UpdateLog updates;
    // Three that the client itself has a use for:
    int chatEffectsDisabled = 0;
    int mouseButtons = 0;
    int inserting = 0;

    void reset();
    int getVarbit(int id);

    // The client changes one before the server does: for a moment, only an answer that comes after
    // it counts, and without one the server's old value comes back.
    void setVarp(int id, int value);
    void setVarbitClient(int id, int value);

    // The server's changes; update() takes them over.
    void set(int value, int id);
    void setVarbit(int value, int id);
    void restoreAll();  // goes back to what the server said last

    void update();
    void refreshMagicVarp(int id);
};

} // namespace rt4

#endif
