#ifndef RT4_ENTITY_H
#define RT4_ENTITY_H

#include "jvm/jvm.h"

namespace rt4 {

class ParticleSystem;

class Entity : public jvm::JObject {  // Java abstract class
public:
    Entity();
    virtual ~Entity();

    virtual jvm::Ref<Entity> createModel();
    virtual bool canMerge();
    virtual void mergeNormals(jvm::Ref<Entity> other, int dx, int dy, int dz, bool hideShared);
    virtual void updateModel(int pitch, int yaw, int roll, int x, int z) = 0;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) = 0;
    virtual int getMinY() = 0;
};

} // namespace rt4

#endif
