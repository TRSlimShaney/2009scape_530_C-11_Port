#ifndef RT4_AREASOUNDMANAGER_H
#define RT4_AREASOUNDMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class AreaSound;
class HashTable;
class LinkedList;
class LocType;
class Npc;
class Player;

class AreaSoundManager : public jvm::JObject {
public:
    static Ref<HashTable> playerSounds;
    static Ref<LinkedList> locSounds;
    static Ref<LinkedList> npcSounds;

    AreaSoundManager();
    virtual ~AreaSoundManager();

    static void remove(Ref<Player> player);
    static void add(int y, Ref<LocType> loc, int rotation, Ref<Npc> npc, int x, int level, Ref<Player> player);
    static void remove(Ref<Npc> npc);
    static void redraw(int loops, int x, int y, int level);
    static void updateMulti();
    static void remove(int x, Ref<LocType> locType, int y, int level);
    static void clear(bool pathingEntities);
    static void redraw(int x, Ref<AreaSound> areaSound, int level, int loops, int y);

    static void clinit();
};

} // namespace rt4

#endif
