#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Npc;
class PathingEntity;

class NpcList {
public:
    static Array<Ref<Npc>> npcs;
    static Array<int> ids;
    static int size;

    static void processAllNpcs();
    static void processEntity(int entitySize, Ref<PathingEntity> entity);
    static void lerpToForceMoveStart(Ref<PathingEntity> entity);
    static void lerpToForceMoveDest(Ref<PathingEntity> entity);
    static void processMovement(Ref<PathingEntity> entity);
    static void processFacing(Ref<PathingEntity> entity);
    static void processAnimations(Ref<PathingEntity> entity);
};

} // namespace rt4

#endif
