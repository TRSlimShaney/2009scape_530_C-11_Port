#ifndef RT4_LOC_H
#define RT4_LOC_H

#include <cstdint>

#include "core/Object.h"
#include "world/Entity.h"

namespace rt4 {

class Client;
class LocType;
class SeqType;
class SoftwareIndexedSprite;

// An object on the map that moves or changes. One that doesn't is only a Model.
class Loc : public Entity {
public:
    // The animation is -1 for none. previous: what was there, or null; it goes on with the same animation.
    Loc(Client& client, int id, int shape, int rotation, int level, int x, int y, int seqId, bool startsAnywhere, const Ref<Entity>& previous);

    virtual void updateModel(Client& client, int pitch, int yaw, int roll, int fineX, int fineY) override;
    virtual void render(Client& client, int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t key, int level) override;
    virtual int getMinY() override { return -32768; }

    Ref<Entity> getEntity(Client& client) { return build(client, false); }  // as it is now; null when there is nothing to see
    void removeShadow(Client& client);
    // Of one that is only a Model. The offset is how far it was moved away from its wall.
    static void removeStaticShadow(Client& client, const LocType& type, int shape, int rotation, int level, int x, int y, int offsetX = 0, int offsetY = 0);

private:
    const int id_, shape_, rotation_, level_, x_, y_;
    bool changesType_ = false;

    Ref<SeqType> seq_;
    int frame_ = 0, nextFrame_ = 0;  // the next can be -1
    int frameTime_ = 0, frameStart_ = 0;

    Ref<SoftwareIndexedSprite> shadow_;  // null when it isn't on the map
    int shadowX_ = 0, shadowY_ = 0, shadowHeight_ = 0;
    bool waitsForShadow_ = true;
    int shadowTypeId_ = -1, shadowFrame_ = -1;  // what it is the shadow of


    Ref<Entity> build(Client& client, bool onlyIfShadowChanges);
    void startSeqOf(Client& client, const LocType& type, int originalSeqId);
    void advance(Client& client, int soundX, int soundY);
    int frameAfter(int frame) const;
};

} // namespace rt4

#endif
