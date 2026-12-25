#ifndef RT4_SOFTWAREMODEL_H
#define RT4_SOFTWAREMODEL_H

#include "jvm/jvm.h"
#include "graphics/Model.h"

namespace rt4 {

class ParticleSystem;
class RawModel;

class SoftwareModel : public Model {
public:
    static Ref<SoftwareModel> locCopyTarget;
    static Ref<SoftwareModel> entityCopyTarget;
    static Ref<SoftwareModel> animCopyTarget;
    static Array<bool> projectTriangle;
    static Array<int> priorityTriangleCounts;
    static Array<int> clippedScreenX;
    static Array<int> vertexDepth;
    static Array<int> projectSceneZ;
    static Array<int> normalTrianglePriority;
    static Array<int> clippedScreenY;
    static Array<int> projectSceneY;
    static Array<int> vertexScreenY;
    static Array<int> clippedLightness;
    static Array<bool> testTriangleX;
    static Array<Array<int>> priorityTriangles;
    static Array<int> highTrianglePriority;
    static Array<int> vertexScreenX;
    static Array<int> lowTrianglePriority;
    static Array<int> projectSceneX;
    static Array<int> deferredTriangles;
    static Array<Array<int>> overflowBucketTriangles;
    static bool useDepthSort;
    static Array<int> locCopyFaceColorA;
    static Array<int16_t> locCopyColors;
    static Array<int8_t> locCopyAlpha;
    static Array<int> locCopyFaceColorB;
    static Array<int> locCopyFaceColorC;
    static int originZ;
    static int originY;
    static int originX;
    static Array<int> triangleDepths;
    static Array<int> depthTriangles;
    static Array<Array<int>> bucketTriangles;
    static Array<int> bucketCounts;
    static Array<int> overflowBucketCounts;
    static Array<int> entityCopyFaceColorC;
    static Array<int> entityCopyFaceColorA;
    static Array<int8_t> entityCopyAlpha;
    static Array<int> entityCopyFaceColorB;
    static Array<int16_t> entityCopyColors;
    static Array<int> animCopyFaceColorC;
    static Array<int16_t> animCopyColors;
    static Array<int> animCopyFaceColorA;
    static Array<int8_t> animCopyAlpha;
    static Array<int> animCopyFaceColorB;
    static bool originValid;
    static int overflowBucketCount;
    Array<int16_t> triangleColors;
    Array<Array<int>> boneVertices;
    Array<int16_t> triangleSources;
    Array<Array<int>> boneTriangles;
    int16_t minX{};
    Array<int> faceColorB;
    Array<int> triangleVertexB;
    int16_t maxX{};
    int16_t minZ{};
    Array<int8_t> trianglePriorities;
    Array<int> textureFacesN;
    Array<int> textureFacesP;
    Array<int> vertexY;
    int16_t lengthXZ{};
    Array<int> vertexX;
    int16_t lengthXYZ{};
    Array<int> triangleVertexC;
    int16_t maxZ{};
    Array<int> textureFacesM;
    int16_t maxY{};
    Array<int16_t> vertexSources;
    int16_t minY{};
    Array<int> vertexZ;
    Array<int> triangleInfo;
    Array<int> faceColorA;
    Array<int8_t> triangleTextureIndex;
    Array<int> triangleVertexA;
    Array<int8_t> triangleAlpha;
    Array<int16_t> triangleTextures;
    int8_t priority = (int8_t)0;
    bool boundsValid = false;
    int vertexCount = 0;
    int triangleCount = 0;
    int texturedFaceCount = 0;
    bool colorsModified = false;

    SoftwareModel();
    SoftwareModel(Ref<RawModel> model, int ambience, int contrast, int lightX, int lightY, int lightZ);
    SoftwareModel(Array<Ref<SoftwareModel>> models, int count);
    virtual ~SoftwareModel();

    using Model::alignToTerrain;
    static void enableDepthSortMode();
    static void enableBucketSortMode();
    void drawTriangle(int index);
    virtual void rotate180() override;
    void recalculateTriangleColors();
    virtual int getMinZ() override;
    virtual int getMinY() override;
    Ref<Model> copy(bool shareAlpha, bool shareColors, Ref<SoftwareModel> model, Array<int8_t> alphaBuffer, Array<int16_t> colorsBuffer, Array<int> faceColorABuffer, Array<int> faceColorBBuffer, Array<int> infoBuffer);
    virtual void rotateX(int angle) override;
    virtual bool hasAnimationBones() override;
    virtual void rotateZ(int angle) override;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, Ref<ParticleSystem> particleSystem) override;
    virtual Ref<SoftwareModel> alignToTerrain(int type, int blendFactor, Array<Array<int>> tileHeights, Array<Array<int>> renderHeights, int sceneX, int baseHeight, int sceneZ, bool makeCopy);
    virtual void rotateCounterClockwise() override;
    virtual void setCamera(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int64_t key) override;
    void drawProjectedTriangle(int index);
    virtual int getMaxZ() override;
    virtual void resize(int scaleX, int scaleY, int scaleZ) override;
    virtual Ref<Model> copyForAnimation(bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual int getLengthXZ() override;
    virtual Ref<Model> mergeWith(Ref<Model> source);
    virtual int getMaxX() override;
    virtual void resetAfterAnimation() override;
    virtual void rotateY(int angle) override;
    virtual void transformBone(int transformType, Array<int> labels, int transformX, int transformY, int transformZ, bool delayed) override;
    bool pointWithinTriangle(int x, int y, int yA, int yB, int yC, int xA, int xB, int xC);
    virtual Ref<Model> copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) override;
    void draw(bool projected, bool picking, int64_t key, int depthOffset, int maxDepth, int roofHidePlane, Ref<ParticleSystem> particleSystem);
    virtual void rotateClockwise() override;
    virtual void renderOnInterface(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int zoom);
    void calculateBounds();
    virtual int getMinX() override;
    virtual void transformMaskedBone(int transformType, Array<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, Array<int> matrix) override;
    virtual void transformShadowBone(int transformType, int transformX, int transformY, int transformZ) override;
    virtual void translate(int dx, int dy, int dz) override;
    virtual Ref<Model> copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) override;

    static void clinit();
};

} // namespace rt4

#endif
