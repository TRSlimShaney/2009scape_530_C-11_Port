#ifndef RT4_ENTITY_H
#define RT4_ENTITY_H

#include <cstdint>

#include "core/Object.h"


namespace rt4 {

class Client;

// Thrown by Entity::render: what else is on its tile isn't drawn either.
struct CannotDraw {};

class Entity : public Object {
public:
    Entity();
    virtual ~Entity();

    virtual Ref<Entity> createModel(Client& client);
    virtual bool canMerge();
    virtual void mergeNormals(Client& client, Ref<Entity> other, int dx, int dy, int dz, bool hideShared);
    virtual void updateModel(Client& client, int pitch, int yaw, int roll, int x, int z) = 0;
    virtual void render(Client& client, int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane) = 0;
    virtual int getMinY() = 0;
    virtual bool isWithoutModel() const { return false; }  // not in the original: see NearModels
};

} // namespace rt4

#endif
