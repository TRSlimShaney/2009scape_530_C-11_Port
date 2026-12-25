#ifndef RT4_SOFTWAREMODEL_H
#define RT4_SOFTWAREMODEL_H

#include "jvm/jvm.h"
#include "rt4/Model.h"

namespace rt4 {

class ParticleSystem;
class RawModel;

class SoftwareModel : public Model {
public:
    static jvm::Ref<SoftwareModel> locCopyTarget;
    static jvm::Ref<SoftwareModel> entityCopyTarget;
    static jvm::Ref<SoftwareModel> animCopyTarget;
    static jvm::JArray<bool> projectTriangle;
    static jvm::JArray<int> priorityTriangleCounts;
    static jvm::JArray<int> clippedScreenX;
    static jvm::JArray<int> vertexDepth;
    static jvm::JArray<int> projectSceneZ;
    static jvm::JArray<int> normalTrianglePriority;
    static jvm::JArray<int> clippedScreenY;
    static jvm::JArray<int> projectSceneY;
    static jvm::JArray<int> vertexScreenY;
    static jvm::JArray<int> clippedLightness;
    static jvm::JArray<bool> testTriangleX;
    static jvm::JArray<jvm::JArray<int> > priorityTriangles;
    static jvm::JArray<int> highTrianglePriority;
    static jvm::JArray<int> vertexScreenX;
    static jvm::JArray<int> lowTrianglePriority;
    static jvm::JArray<int> projectSceneX;
    static jvm::JArray<int> deferredTriangles;
    static jvm::JArray<jvm::JArray<int> > overflowBucketTriangles;
    static bool useDepthSort;
    static jvm::JArray<int> locCopyFaceColorA;
    static jvm::JArray<int16_t> locCopyColors;
    static jvm::JArray<int8_t> locCopyAlpha;
    static jvm::JArray<int> locCopyFaceColorB;
    static jvm::JArray<int> locCopyFaceColorC;
    static int originZ;
    static int originY;
    static int originX;
    static jvm::JArray<int> triangleDepths;
    static jvm::JArray<int> depthTriangles;
    static jvm::JArray<jvm::JArray<int> > bucketTriangles;
    static jvm::JArray<int> bucketCounts;
    static jvm::JArray<int> overflowBucketCounts;
    static jvm::JArray<int> entityCopyFaceColorC;
    static jvm::JArray<int> entityCopyFaceColorA;
    static jvm::JArray<int8_t> entityCopyAlpha;
    static jvm::JArray<int> entityCopyFaceColorB;
    static jvm::JArray<int16_t> entityCopyColors;
    static jvm::JArray<int> animCopyFaceColorC;
    static jvm::JArray<int16_t> animCopyColors;
    static jvm::JArray<int> animCopyFaceColorA;
    static jvm::JArray<int8_t> animCopyAlpha;
    static jvm::JArray<int> animCopyFaceColorB;
    static bool originValid;
    static int overflowBucketCount;
    jvm::JArray<int16_t> triangleColors;
    jvm::JArray<jvm::JArray<int> > boneVertices;
    jvm::JArray<int16_t> triangleSources;
    jvm::JArray<jvm::JArray<int> > boneTriangles;
    int16_t minX{};
    jvm::JArray<int> faceColorB;
    jvm::JArray<int> triangleVertexB;
    int16_t maxX{};
    int16_t minZ{};
    jvm::JArray<int8_t> trianglePriorities;
    jvm::JArray<int> textureFacesN;
    jvm::JArray<int> textureFacesP;
    jvm::JArray<int> vertexY;
    int16_t lengthXZ{};
    jvm::JArray<int> vertexX;
    int16_t lengthXYZ{};
    jvm::JArray<int> triangleVertexC;
    int16_t maxZ{};
    jvm::JArray<int> textureFacesM;
    int16_t maxY{};
    jvm::JArray<int16_t> vertexSources;
    int16_t minY{};
    jvm::JArray<int> vertexZ;
    jvm::JArray<int> triangleInfo;
    jvm::JArray<int> faceColorA;
    jvm::JArray<int8_t> triangleTextureIndex;
    jvm::JArray<int> triangleVertexA;
    jvm::JArray<int8_t> triangleAlpha;
    jvm::JArray<int16_t> triangleTextures;
    int8_t priority = (int8_t)0;
    bool boundsValid = false;
    int vertexCount = 0;
    int triangleCount = 0;
    int texturedFaceCount = 0;
    bool colorsModified = false;

    SoftwareModel();
    SoftwareModel(jvm::Ref<RawModel> model, int ambience, int contrast, int lightX, int lightY, int lightZ);
    SoftwareModel(jvm::JArray<jvm::Ref<SoftwareModel> > models, int count);
    virtual ~SoftwareModel();

    using Model::alignToTerrain;
    static void enableDepthSortMode();
    static void enableBucketSortMode();
    void drawTriangle(int index);
    virtual void rotate180() override;
    void recalculateTriangleColors();
    virtual int getMinZ() override;
    virtual int getMinY() override;
    jvm::Ref<Model> copy(bool shareAlpha, bool shareColors, jvm::Ref<SoftwareModel> model, jvm::JArray<int8_t> alphaBuffer, jvm::JArray<int16_t> colorsBuffer, jvm::JArray<int> faceColorABuffer, jvm::JArray<int> faceColorBBuffer, jvm::JArray<int> infoBuffer);
    virtual void rotateX(int angle) override;
    virtual bool hasAnimationBones() override;
    virtual void rotateZ(int angle) override;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) override;
    virtual jvm::Ref<SoftwareModel> alignToTerrain(int type, int blendFactor, jvm::JArray<jvm::JArray<int> > tileHeights, jvm::JArray<jvm::JArray<int> > renderHeights, int sceneX, int baseHeight, int sceneZ, bool makeCopy);
    virtual void rotateCounterClockwise() override;
    virtual void setCamera(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int64_t key) override;
    void drawProjectedTriangle(int index);
    virtual int getMaxZ() override;
    virtual void resize(int scaleX, int scaleY, int scaleZ) override;
    virtual jvm::Ref<Model> copyForAnimation(bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual int getLengthXZ() override;
    virtual jvm::Ref<Model> mergeWith(jvm::Ref<Model> source);
    virtual int getMaxX() override;
    virtual void resetAfterAnimation() override;
    virtual void rotateY(int angle) override;
    virtual void transformBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed) override;
    bool pointWithinTriangle(int x, int y, int yA, int yB, int yC, int xA, int xB, int xC);
    virtual jvm::Ref<Model> copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) override;
    void draw(bool projected, bool picking, int64_t key, int depthOffset, int maxDepth, int roofHidePlane, jvm::Ref<ParticleSystem> particleSystem);
    virtual void rotateClockwise() override;
    virtual void renderOnInterface(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int zoom);
    void calculateBounds();
    virtual int getMinX() override;
    virtual void transformMaskedBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, jvm::JArray<int> matrix) override;
    virtual void transformShadowBone(int transformType, int transformX, int transformY, int transformZ) override;
    virtual void translate(int dx, int dy, int dz) override;
    virtual jvm::Ref<Model> copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) override;

    static void clinit();
};

} // namespace rt4

#endif
