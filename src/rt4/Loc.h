#ifndef RT4_LOC_H
#define RT4_LOC_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class LocType;
class ParticleSystem;
class SeqType;
class SoftwareIndexedSprite;

class Loc : public Entity {
public:
    static jvm::JArray<int> LAYERS;
    static jvm::Ref<SoftwareIndexedSprite> sprite1;
    jvm::Ref<ParticleSystem> particles;
    int shadowX = 0;
    bool hasMultiLoc = false;
    int shadowElevation = 0;
    bool shadowDirty = true;
    jvm::Ref<SoftwareIndexedSprite> sprite2;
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
    jvm::Ref<SeqType> seq;
    int seqFrame{};
    int seqNextFrame{};
    int seqFrameProgress{};
    int seqStartLoop{};

    Loc(int locId, int shape, int orientation, int level, int tileX, int tileY, int seqId, bool randomizeAnim, jvm::Ref<Entity> previous);
    virtual ~Loc();

    static void buildStaticShadow(jvm::Ref<LocType> locType, int offsetY, int orientation, int offsetX, int shape, int tileX, int tileY, int level);
    virtual void updateModel(int pitch, int yaw, int roll, int centerFineX, int centerFineY) override;
    virtual void render(int pitch, int yaw, int roll, int cameraX, int cameraY, int cameraZ, int sinPitch, int cosPitch, int64_t uid, int key, jvm::Ref<ParticleSystem> particleSystem) override;
    void resetShadow();
    void finalize();
    void advanceAnimation(int soundFineY, int soundFineX);
    jvm::Ref<Entity> getOrBuildEntity(bool updateShadow);
    jvm::Ref<Entity> getEntity();
    virtual int getMinY() override;

    static void clinit();
};

} // namespace rt4

#endif
