#ifndef RT4_AREASOUNDMANAGER_H
#define RT4_AREASOUNDMANAGER_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class LocType;
class Npc;
class Player;

// The sounds that locs, NPCs and players make all the time, louder the closer they are.
class AreaSoundManager {
    Client& client_;

public:
    explicit AreaSoundManager(Client& client);
    ~AreaSoundManager();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only AreaSoundManager.cpp knows

    void add(const Ref<LocType>& loc, int rotation, int level, int x, int y);
    void add(const Ref<Npc>& npc, int level);
    void addOrUpdate(const Ref<Player>& player, int level);
    void remove(const Ref<LocType>& loc, int level, int x, int y);
    void remove(const Ref<Npc>& npc);
    void remove(const Ref<Player>& player);
    void clear(bool npcsAndPlayers);

    void updateMulti();  // after a variable has changed that decides what locs and NPCs look like
    void update(int cycles, int xFine, int yFine, int level);  // for this place of the listener
};

} // namespace rt4

#endif
