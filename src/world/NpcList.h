#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "world/Npc.h"

namespace rt4 {

class Client;

class NpcList {
    Client& client_;


public:
    explicit NpcList(Client& client);

    UniqueArray<Ref<Npc>> npcs = UniqueArray<Ref<Npc>>(32768);
    UniqueArray<int> ids = UniqueArray<int>(32768);  // of those around; the first "size"
    int size = 0;

    void update();
    void clear();
    void updateLoginScreen();  // some walk around behind it
};

} // namespace rt4

#endif
