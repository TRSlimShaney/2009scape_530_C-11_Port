#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Npc;
class PathingEntity;

class NpcList : public jvm::JObject {
public:
    static JArray<Ref<Npc>> npcs;
    static JArray<int> ids;
    static int size;

    NpcList();
    virtual ~NpcList();

    static void processAllNpcs();
    static void processEntity(int entitySize, Ref<PathingEntity> entity);
    static void lerpToForceMoveStart(Ref<PathingEntity> entity);
    static void lerpToForceMoveDest(Ref<PathingEntity> entity);
    static void processMovement(Ref<PathingEntity> entity);
    static void processFacing(Ref<PathingEntity> entity);
    static void processAnimations(Ref<PathingEntity> entity);

    static void clinit();
};

} // namespace rt4

#endif
