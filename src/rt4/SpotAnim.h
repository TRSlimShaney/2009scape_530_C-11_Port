#ifndef RT4_SPOTANIM_H
#define RT4_SPOTANIM_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class Model;
class ParticleSystem;
class SeqType;

class SpotAnim : public Entity {
public:
    jvm::Ref<ParticleSystem> particleSystem;
    int seqFrame = 0;
    int seqNextFrame = -1;
    int minY = -32768;
    bool finished = false;
    int frameClock = 0;
    int posY{};
    int posX{};
    int plane{};
    int endLoop{};
    int spotAnimTypeId{};
    int z{};
    jvm::Ref<SeqType> seq;

    SpotAnim(int spotAnimTypeId, int plane, int posX, int posY, int z, int startLoop, int duration);
    virtual ~SpotAnim();

    jvm::Ref<Model> getModel();
    virtual int getMinY() override;
    virtual void render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) override;
    void advanceAnimation(int delta);
    virtual void updateModel(int x, int z, int y, int yaw, int pitch) override;
};

} // namespace rt4

#endif
