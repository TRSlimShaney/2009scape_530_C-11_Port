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
    static JArray<bool> projectTriangle;
    static JArray<int> priorityTriangleCounts;
    static JArray<int> clippedScreenX;
    static JArray<int> vertexDepth;
    static JArray<int> projectSceneZ;
    static JArray<int> normalTrianglePriority;
    static JArray<int> clippedScreenY;
    static JArray<int> projectSceneY;
    static JArray<int> vertexScreenY;
    static JArray<int> clippedLightness;
    static JArray<bool> testTriangleX;
    static JArray<JArray<int>> priorityTriangles;
    static JArray<int> highTrianglePriority;
    static JArray<int> vertexScreenX;
    static JArray<int> lowTrianglePriority;
    static JArray<int> projectSceneX;
    static JArray<int> deferredTriangles;
    static JArray<JArray<int>> overflowBucketTriangles;
    static bool useDepthSort;
    static JArray<int> locCopyFaceColorA;
    static JArray<int16_t> locCopyColors;
    static JArray<int8_t> locCopyAlpha;
    static JArray<int> locCopyFaceColorB;
    static JArray<int> locCopyFaceColorC;
    static int originZ;
    static int originY;
    static int originX;
    static JArray<int> triangleDepths;
    static JArray<int> depthTriangles;
    static JArray<JArray<int>> bucketTriangles;
    static JArray<int> bucketCounts;
    static JArray<int> overflowBucketCounts;
    static JArray<int> entityCopyFaceColorC;
    static JArray<int> entityCopyFaceColorA;
    static JArray<int8_t> entityCopyAlpha;
    static JArray<int> entityCopyFaceColorB;
    static JArray<int16_t> entityCopyColors;
    static JArray<int> animCopyFaceColorC;
    static JArray<int16_t> animCopyColors;
    static JArray<int> animCopyFaceColorA;
    static JArray<int8_t> animCopyAlpha;
    static JArray<int> animCopyFaceColorB;
    static bool originValid;
    static int overflowBucketCount;
    JArray<int16_t> triangleColors;
    JArray<JArray<int>> boneVertices;
    JArray<int16_t> triangleSources;
    JArray<JArray<int>> boneTriangles;
    int16_t minX{};
    JArray<int> faceColorB;
    JArray<int> triangleVertexB;
    int16_t maxX{};
    int16_t minZ{};
    JArray<int8_t> trianglePriorities;
    JArray<int> textureFacesN;
    JArray<int> textureFacesP;
    JArray<int> vertexY;
    int16_t lengthXZ{};
    JArray<int> vertexX;
    int16_t lengthXYZ{};
    JArray<int> triangleVertexC;
    int16_t maxZ{};
    JArray<int> textureFacesM;
    int16_t maxY{};
    JArray<int16_t> vertexSources;
    int16_t minY{};
    JArray<int> vertexZ;
    JArray<int> triangleInfo;
    JArray<int> faceColorA;
    JArray<int8_t> triangleTextureIndex;
    JArray<int> triangleVertexA;
    JArray<int8_t> triangleAlpha;
    JArray<int16_t> triangleTextures;
    int8_t priority = (int8_t)0;
    bool boundsValid = false;
    int vertexCount = 0;
    int triangleCount = 0;
    int texturedFaceCount = 0;
    bool colorsModified = false;

    SoftwareModel();
    SoftwareModel(Ref<RawModel> model, int ambience, int contrast, int lightX, int lightY, int lightZ);
    SoftwareModel(JArray<Ref<SoftwareModel>> models, int count);
    virtual ~SoftwareModel();

    using Model::alignToTerrain;
    static void enableDepthSortMode();
    static void enableBucketSortMode();
    void drawTriangle(int index);
    virtual void rotate180() override;
    void recalculateTriangleColors();
    virtual int getMinZ() override;
    virtual int getMinY() override;
    Ref<Model> copy(bool shareAlpha, bool shareColors, Ref<SoftwareModel> model, JArray<int8_t> alphaBuffer, JArray<int16_t> colorsBuffer, JArray<int> faceColorABuffer, JArray<int> faceColorBBuffer, JArray<int> infoBuffer);
    virtual void rotateX(int angle) override;
    virtual bool hasAnimationBones() override;
    virtual void rotateZ(int angle) override;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneZ, int sceneY, int64_t key, int plane, Ref<ParticleSystem> particleSystem) override;
    virtual Ref<SoftwareModel> alignToTerrain(int type, int blendFactor, JArray<JArray<int>> tileHeights, JArray<JArray<int>> renderHeights, int sceneX, int baseHeight, int sceneZ, bool makeCopy);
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
    virtual void transformBone(int transformType, JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed) override;
    bool pointWithinTriangle(int x, int y, int yA, int yB, int yC, int xA, int xB, int xC);
    virtual Ref<Model> copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) override;
    void draw(bool projected, bool picking, int64_t key, int depthOffset, int maxDepth, int roofHidePlane, Ref<ParticleSystem> particleSystem);
    virtual void rotateClockwise() override;
    virtual void renderOnInterface(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int zoom);
    void calculateBounds();
    virtual int getMinX() override;
    virtual void transformMaskedBone(int transformType, JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, JArray<int> matrix) override;
    virtual void transformShadowBone(int transformType, int transformX, int transformY, int transformZ) override;
    virtual void translate(int dx, int dy, int dz) override;
    virtual Ref<Model> copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) override;

    static void clinit();
};

} // namespace rt4

#endif
