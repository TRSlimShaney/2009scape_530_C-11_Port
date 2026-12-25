#ifndef RT4_LOC_H
#define RT4_LOC_H

#include "jvm/jvm.h"
#include "world/Entity.h"

namespace rt4 {

class LocType;
class ParticleSystem;
class SeqType;
class SoftwareIndexedSprite;

class Loc : public Entity {
public:
    static JArray<int> LAYERS;
    static Ref<SoftwareIndexedSprite> sprite1;
    Ref<ParticleSystem> particles;
    int shadowX = 0;
    bool hasMultiLoc = false;
    int shadowElevation = 0;
    bool shadowDirty = true;
    Ref<SoftwareIndexedSprite> sprite2;
    int MIN_Y = -32768;
    int shadowY = 0;
    int lastLocTypeId = -1;
    int lastSeqFrame = -1;
    int level{};
    int orientation{};
    int tileX{};
    int shape{};
    int locId{};
    int tileY{};
    Ref<SeqType> seq;
    int seqFrame{};
    int seqNextFrame{};
    int seqFrameProgress{};
    int seqStartLoop{};

    Loc(int locId, int shape, int orientation, int level, int tileX, int tileY, int seqId, bool randomizeAnim, Ref<Entity> previous);
    virtual ~Loc();

    static void buildStaticShadow(Ref<LocType> locType, int offsetY, int orientation, int offsetX, int shape, int tileX, int tileY, int level);
    virtual void updateModel(int pitch, int yaw, int roll, int centerFineX, int centerFineY) override;
    virtual void render(int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t uid, int key, Ref<ParticleSystem> particleSystem) override;
    void resetShadow();
    void finalize();
    void advanceAnimation(int soundFineY, int soundFineX);
    Ref<Entity> getOrBuildEntity(bool updateShadow);
    Ref<Entity> getEntity();
    virtual int getMinY() override;

    static void clinit();
};

} // namespace rt4

#endif
