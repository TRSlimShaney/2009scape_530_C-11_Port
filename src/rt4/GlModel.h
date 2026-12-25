#ifndef RT4_GLMODEL_H
#define RT4_GLMODEL_H

#include "jvm/jvm.h"
#include "rt4/gen/JavaExternals.h"
#include "rt4/Model.h"

namespace rt4 {

class Buffer;
class Entity;
class GlBoundingBox;
class GlBuffer;
class GlModelRecoloring;
class GlVertexBufferObject;
class ParticleSystem;
class RawModel;
class SoftwareIndexedSprite;

class GlModel : public Model {
public:
    static bool arbVboSupported;
    static jvm::Ref<Buffer> tempBuffer;
    static jvm::Ref<GlModel> entityCopyScratch;
    static jvm::Ref<GlModel> entityCopyTarget;
    static jvm::Ref<GlModel> animCopyScratch;
    static jvm::Ref<GlModel> animCopyTarget;
    static jvm::Ref<GlModel> locCopyScratch;
    static jvm::Ref<GlModel> locCopyTarget;
    static jvm::JArray<int> pickVertexScreenY;
    static jvm::JArray<int> pickVertexScreenX;
    static bool originValid;
    static float sphericalU;
    static jvm::JArray<int64_t> aLongArray10;
    static jvm::Ref<jext::java_nio_ByteBuffer> aByteBuffer9;
    static float planarV;
    static int originX;
    static float sphericalV;
    static int originZ;
    static float cylindricalU;
    static float planarU;
    static int originY;
    static float cylindricalV;
    static int pickScreenX;
    jvm::JArray<int16_t> triangleColors;
    jvm::JArray<int16_t> normalX;
    jvm::JArray<int16_t> triangleVertexA;
    jvm::Ref<GlVertexBufferObject> interleavedVbo;
    jvm::JArray<int16_t> triangleSources;
    jvm::Ref<GlBuffer> colorBuffer;
    jvm::Ref<GlBuffer> normalsBuffer;
    jvm::JArray<int8_t> triangleAlpha;
    jvm::Ref<GlBuffer> texCoordBuffer;
    int16_t contrast{};
    jvm::JArray<int8_t> triangleBones;
    jvm::JArray<int> vertexX;
    jvm::JArray<float> vertexS;
    jvm::JArray<jvm::JArray<int> > boneVertices;
    jvm::JArray<int16_t> normalY;
    jvm::JArray<int16_t> triangleTextures;
    jvm::JArray<int16_t> vertexLookup;
    jvm::JArray<jvm::JArray<int> > boneTriangles;
    jvm::JArray<int16_t> triangleVertexB;
    jvm::JArray<int16_t> triangleVertexC;
    jvm::JArray<int16_t> vertexSources;
    jvm::Ref<GlBoundingBox> bounds;
    jvm::JArray<int16_t> normalZ;
    jvm::JArray<int> vertexOffsets;
    jvm::Ref<GlBuffer> vertexBuffer;
    jvm::JArray<int> textureGroupOffsets;
    jvm::JArray<int16_t> normalMagnitude;
    jvm::Ref<GlModelRecoloring> recoloring;
    jvm::JArray<int> vertexBones;
    jvm::JArray<int> vertexY;
    jvm::Ref<GlBuffer> indexBuffer;
    jvm::JArray<float> vertexT;
    jvm::JArray<int> vertexZ;
    int16_t ambient{};
    bool mergeable = false;
    int vertexCount = 0;
    int uniqueVertexCount = 0;
    int8_t updateFlags = (int8_t)0;
    int8_t deferredReleaseFlags = (int8_t)0;
    int triangleCount = 0;

    GlModel();
    GlModel(jvm::Ref<RawModel> model, int ambience, int contrast, bool sortByPriority);
    virtual ~GlModel();

    using Model::alignToTerrain;
    static int getDominantAxis(float x, float y, float z);
    static void calculateCylindricalUV(int vx, int vy, int vz, int cx, int cy, int cz, jvm::JArray<float> matrix, float scale, int direction, float speed);
    static int packColorToRGBA(int color, int16_t texture, int lightness, int8_t alpha);
    static jvm::JArray<float> buildTextureTransformMatrix(int faceP, int faceM, int faceN, int rotation, float scaleX, float scaleY, float scaleZ);
    static void calculateSphericalUV(int vx, int vy, int vz, int cx, int cy, int cz, jvm::JArray<float> matrix, int direction, float speed);
    static void calculatePlanarUV(int vx, int vy, int vz, int cx, int cy, int cz, int axis, jvm::JArray<float> matrix, int direction, float speed, float transU, float transV);
    static void initCopyTargets();
    virtual jvm::Ref<Model> copyForAnimation(bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual void render(int yaw, int sinCameraPitch, int cosCameraPitch, int sinCameraYaw, int cosCameraYaw, int sceneX, int sceneY, int sceneZ, int64_t key, int plane, jvm::Ref<ParticleSystem> particleSystem) override;
    void rotateClockwiseAll();
    int getAmbientIntensity();
    virtual void rotateZ(int angle) override;
    virtual int getMaxX() override;
    virtual int getMaxZ() override;
    virtual bool canMerge() override;
    virtual int getMinZ() override;
    virtual void translate(int dx, int dy, int dz) override;
    virtual jvm::Ref<Model> copyForLoc(bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual void mergeNormals(jvm::Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool recolor) override;
    virtual void setCamera(int yaw, int roll, int pitch, int offsetX, int offsetY, int offsetZ, int64_t key) override;
    int16_t findOrCreateVertex(jvm::Ref<RawModel> model, int vertexIndex, int64_t key, int normalX, int normalY, int normalZ, int normalMagnitude, float u, float v);
    virtual void rotateY(int angle) override;
    virtual void transformMaskedBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed, int mask, jvm::JArray<int> matrix) override;
    virtual int getMinY() override;
    void createBones();
    void setDiffuseIntensity(int value);
    void rotate180All();
    virtual void resize(int scaleX, int scaleY, int scaleZ) override;
    virtual jvm::Ref<Model> copyForEntity(bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual void rotate180() override;
    void buildIndexBuffer();
    void setAmbientIntensity(int value);
    virtual bool hasAnimationBones() override;
    void retexture(int16_t oldTexture, int16_t newTexture);
    void calculateBounds();
    void recolor(int16_t oldColor, int16_t newColor);
    void alignToTerrain(int type, int blendFactor, jvm::Ref<GlModel> model, jvm::JArray<jvm::JArray<int> > tileHeights, jvm::JArray<jvm::JArray<int> > renderHeights, int sceneX, int baseHeight, int sceneZ);
    void uploadBuffers(bool releaseVertices, bool releaseColors, bool releaseNormals, bool buildIndex, bool releaseBones, bool pack);
    void packInterleavedVertexData(bool useVbo, bool packVertices, bool packColors, bool packNormals, bool packTexCoords);
    jvm::Ref<Model> copyToTarget(bool shareAlpha, bool shareColors, bool shareNormals, jvm::Ref<GlModel> target, jvm::Ref<GlModel> scratch);
    virtual jvm::Ref<Entity> createModel() override;
    int getDiffuseIntensity();
    void rotateCounterClockwiseAll();
    jvm::Ref<GlModel> deepCopy(bool shareXZ, bool shareY, bool shareColors, bool shareAlpha, bool shareNormals, bool shareNormalsValid, bool shareColorBuffer, bool shareTriangles, bool shareTextures);
    virtual void rotateCounterClockwise() override;
    bool pointWithinTriangle(int pointX, int pointY, int y0, int y1, int y2, int x0, int x1, int x2);
    virtual int getLengthXZ() override;
    virtual void transformBone(int transformType, jvm::JArray<int> labels, int transformX, int transformY, int transformZ, bool delayed) override;
    virtual void transformShadowBone(int transformType, int transformX, int transformY, int transformZ) override;
    virtual int getMinX() override;
    void ensureBuffersAndDraw();
    virtual void resetAfterAnimation() override;
    void mirrorZ();
    virtual void rotateX(int angle) override;
    void rotate45Degrees();
    jvm::Ref<SoftwareIndexedSprite> projectShadow(jvm::Ref<SoftwareIndexedSprite> sprite);
    virtual void rotateClockwise() override;

    static void clinit();
};

} // namespace rt4

#endif
