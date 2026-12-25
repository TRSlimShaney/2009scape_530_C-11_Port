#ifndef RT4_MODEL_H
#define RT4_MODEL_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class AnimBase;
class AnimFrame;
class AnimFrameset;
class ParticleSystem;

class Model : public Entity {  // Java abstract class
public:
    static jvm::JArray<int64_t> pickResults;
    bool pickable = false;

    Model();
    virtual ~Model();

    static int interpolateHeight(jvm::JArray<jvm::JArray<int> > heightMap, int xFine, int yFine);
    virtual int getMaxZ() = 0;
    virtual int getMinY() override = 0;
    virtual bool hasAnimationBones() = 0;
    virtual void rotate180() = 0;
    void applyAnimationBlend(jvm::Ref<AnimBase> base, jvm::Ref<AnimFrame> frame1, jvm::Ref<AnimFrame> frame2, int tweenDelta, int tweenLength, jvm::JArray<bool> mask, bool maskValue, bool applyVertices, int partMask, jvm::JArray<int> partLabels);
    virtual void rotateY(int angle) = 0;
    void applyShadowAnimation(jvm::Ref<AnimFrameset> frameset, int frameIndex);
    virtual void resetAfterAnimation() = 0;
    void applyAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, int tweenDelta, int tweenLength, bool applyVertices);
    virtual void resize(int scaleX, int scaleY, int scaleZ) = 0;
    virtual jvm::Ref<Model> copyForAnimation(bool shareAlpha, bool shareColors, bool shareBones) = 0;
    virtual int getMaxX() = 0;
    virtual int getMinX() = 0;
    virtual void rotateCounterClockwise() = 0;
    virtual void rotateZ(int angle) = 0;
    void applyMaskedAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, int tweenDelta, int tweenLength, int partMask, bool applyVertices, jvm::JArray<int> partLabels);
    virtual int getLengthXZ() = 0;
    virtual void transformShadowBone(int type, int x, int y, int z) = 0;
    virtual jvm::Ref<Model> copyForLoc(bool shareAlpha, bool shareColors, bool shareBones) = 0;
    virtual void transformBone(int type, jvm::JArray<int> bones, int x, int y, int z, bool applyVertices) = 0;
    void applyDualAnimation(jvm::Ref<AnimFrameset> frameset1, int frameIndex1, jvm::Ref<AnimFrameset> tweenFrameset1, int tweenIndex1, int tweenDelta1, int tweenLength1, jvm::Ref<AnimFrameset> frameset2, int frameIndex2, jvm::Ref<AnimFrameset> tweenFrameset2, int tweenIndex2, int tweenDelta2, int tweenLength2, jvm::JArray<bool> mask, bool applyVertices);
    virtual void setCamera(int yaw, int yOffset, int pitch, int xOffset, int zNear, int zFar, int64_t pickKey) = 0;
    virtual jvm::Ref<Model> copyForEntity(bool shareAlpha, bool shareColors, bool shareBones) = 0;
    void alignToTerrain(jvm::JArray<jvm::JArray<int> > heightMap, int xFine, int height, int yFine, int sizeX, int sizeY);
    virtual void rotateX(int angle) = 0;
    virtual void updateModel(int pitch, int yaw, int roll, int x, int z) override;
    virtual void translate(int x, int y, int z) = 0;
    virtual int getMinZ() = 0;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) override = 0;
    virtual void transformMaskedBone(int type, jvm::JArray<int> bones, int x, int y, int z, bool applyVertices, int partBits, jvm::JArray<int> partLabels) = 0;
    virtual void rotateClockwise() = 0;

    static void clinit();
};

} // namespace rt4

#endif
