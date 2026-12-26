#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Npc;

class NpcList {
public:
    static UniqueArray<Ref<Npc>> npcs;
    static UniqueArray<int> ids;  // of those around; the first "size"
    static int size;

    static void update();
    static void clear();
    static void updateLoginScreen();  // some walk around behind it
};

} // namespace rt4

#endif
