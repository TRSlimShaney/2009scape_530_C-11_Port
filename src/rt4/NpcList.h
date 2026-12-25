#ifndef RT4_NPCLIST_H
#define RT4_NPCLIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Npc;
class PathingEntity;

class NpcList : public jvm::JObject {
public:
    static jvm::JArray<jvm::Ref<Npc> > npcs;
    static jvm::JArray<int> ids;
    static int size;

    NpcList();
    virtual ~NpcList();

    static void processAllNpcs();
    static void processEntity(int entitySize, jvm::Ref<PathingEntity> entity);
    static void lerpToForceMoveStart(jvm::Ref<PathingEntity> entity);
    static void lerpToForceMoveDest(jvm::Ref<PathingEntity> entity);
    static void processMovement(jvm::Ref<PathingEntity> entity);
    static void processFacing(jvm::Ref<PathingEntity> entity);
    static void processAnimations(jvm::Ref<PathingEntity> entity);

    static void clinit();
};

} // namespace rt4

#endif
