#ifndef RT4_AREASOUNDMANAGER_H
#define RT4_AREASOUNDMANAGER_H

#include "core/Object.h"

namespace rt4 {

class LocType;
class Npc;
class Player;

// The sounds that locs, NPCs and players make all the time, louder the closer they are.
class AreaSoundManager {
public:
    static void add(const Ref<LocType>& loc, int rotation, int level, int x, int y);
    static void add(const Ref<Npc>& npc, int level);
    static void addOrUpdate(const Ref<Player>& player, int level);
    static void remove(const Ref<LocType>& loc, int level, int x, int y);
    static void remove(const Ref<Npc>& npc);
    static void remove(const Ref<Player>& player);
    static void clear(bool npcsAndPlayers);

    static void updateMulti();  // after a variable has changed that decides what locs and NPCs look like
    static void update(int cycles, int xFine, int yFine, int level);  // for this place of the listener
};

} // namespace rt4

#endif
