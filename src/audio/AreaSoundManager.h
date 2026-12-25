#ifndef RT4_AREASOUNDMANAGER_H
#define RT4_AREASOUNDMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class AreaSound;
template <typename T> class HashTable;
template <typename T> class LinkedList;
class LocType;
class Npc;
class Player;

class AreaSoundManager {
public:
    static Ref<HashTable<AreaSound>> playerSounds;
    static Ref<LinkedList<AreaSound>> locSounds;
    static Ref<LinkedList<AreaSound>> npcSounds;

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
