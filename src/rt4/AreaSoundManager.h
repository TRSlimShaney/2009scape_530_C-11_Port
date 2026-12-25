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
    static jvm::Ref<HashTable> playerSounds;
    static jvm::Ref<LinkedList> locSounds;
    static jvm::Ref<LinkedList> npcSounds;

    AreaSoundManager();
    virtual ~AreaSoundManager();

    static void remove(jvm::Ref<Player> player);
    static void add(int y, jvm::Ref<LocType> loc, int rotation, jvm::Ref<Npc> npc, int x, int level, jvm::Ref<Player> player);
    static void remove(jvm::Ref<Npc> npc);
    static void redraw(int loops, int x, int y, int level);
    static void updateMulti();
    static void remove(int x, jvm::Ref<LocType> locType, int y, int level);
    static void clear(bool pathingEntities);
    static void redraw(int x, jvm::Ref<AreaSound> areaSound, int level, int loops, int y);

    static void clinit();
};

} // namespace rt4

#endif
