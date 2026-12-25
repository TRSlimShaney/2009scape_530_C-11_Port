#ifndef RT4_OBJSTACK_H
#define RT4_OBJSTACK_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class ParticleSystem;

class ObjStack : public Entity {
public:
    int amount{};
    int type{};
    int minY = -32768;

    ObjStack();
    virtual ~ObjStack();

    virtual void updateModel(int x, int z, int y, int yaw, int pitch) override;
    virtual void render(int orientation, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int x, int z, int y, int64_t key, int bitset, jvm::Ref<ParticleSystem> particles) override;
    virtual int getMinY() override;
};

} // namespace rt4

#endif
