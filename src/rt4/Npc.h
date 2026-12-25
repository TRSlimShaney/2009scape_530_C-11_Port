#ifndef RT4_NPC_H
#define RT4_NPC_H

#include "jvm/jvm.h"
#include "rt4/PathingEntity.h"

namespace rt4 {

class NpcType;
class ParticleSystem;

class Npc : public PathingEntity {
public:
    jvm::Ref<NpcType> type;

    Npc();
    virtual ~Npc();

    static int getSound(jvm::Ref<Npc> npc);
    void finalize();
    virtual int getMinY() override;
    virtual void render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) override;
    virtual int getBasId() override;
    virtual void updateModel(int x, int z, int y, int yaw, int pitch) override;
    virtual bool isVisible() override;
    void setNpcType(jvm::Ref<NpcType> npcType);
};

} // namespace rt4

#endif
