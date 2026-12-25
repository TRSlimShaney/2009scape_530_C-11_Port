#ifndef RT4_NPC_H
#define RT4_NPC_H

#include "jvm/jvm.h"
#include "world/PathingEntity.h"

namespace rt4 {

class NpcType;
class ParticleSystem;

class Npc : public PathingEntity {
public:
    Ref<NpcType> type;

    Npc();
    virtual ~Npc();

    static int getSound(Ref<Npc> npc);
    void finalize();
    virtual int getMinY() override;
    virtual void render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, Ref<ParticleSystem> particles) override;
    virtual int getBasId() override;
    virtual void updateModel(int x, int z, int y, int yaw, int pitch) override;
    virtual bool isVisible() override;
    void setNpcType(Ref<NpcType> npcType);
};

} // namespace rt4

#endif
