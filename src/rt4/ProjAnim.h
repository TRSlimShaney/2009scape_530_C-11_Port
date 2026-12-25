#ifndef RT4_PROJANIM_H
#define RT4_PROJANIM_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class Model;
class ParticleSystem;
class SeqType;

class ProjAnim : public Entity {
public:
    double velocityX{};
    double y{};
    double accelerationZ{};
    jvm::Ref<ParticleSystem> particleSystem;
    double velocityZ{};
    double z{};
    int pitch{};
    double velocityY{};
    double x{};
    double velocity{};
    int yaw{};
    int frameCycle = 0;
    bool isMobile = false;
    int seqNextFrame = -1;
    int seqFrame = 0;
    int minY = -32768;
    int lastCycle{};
    int sourceX{};
    int targetIndex{};
    int spotanimId{};
    int currentPlane{};
    int elevationPitch{};
    int sourceY{};
    int baseZ{};
    int arcScale{};
    int firstCycle{};
    int sourceZ{};
    jvm::Ref<SeqType> seq;

    ProjAnim(int spotanimId, int plane, int sourceX, int sourceY, int sourceZ, int firstCycle, int lastCycle, int elevationPitch, int arcScale, int targetIndex, int baseZ);
    virtual ~ProjAnim();

    virtual void updateModel(int x, int z, int y, int yaw, int pitch) override;
    jvm::Ref<Model> getModel();
    void update(int delta);
    void setTarget(int targetY, int cycle, int targetZ, int targetX);
    virtual void render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) override;
    virtual int getMinY() override;
};

} // namespace rt4

#endif
