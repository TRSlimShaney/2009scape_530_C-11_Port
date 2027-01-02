#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "core/Array.h"
#include "core/PagedArray.h"
#include "world/Npc.h"

namespace rt4 {

class Client;

class NpcList {
    Client& client_;


public:
    explicit NpcList(Client& client);

    PagedArray<Ref<Npc>> npcs = PagedArray<Ref<Npc>>(32768);
    PagedArray<int> ids = PagedArray<int>(32768);  // of those around; the first "size"
    int size = 0;

    void update();
    void clear();
    void updateLoginScreen();  // some walk around behind it
};

} // namespace rt4

#endif
