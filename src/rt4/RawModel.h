#ifndef RT4_RAWMODEL_H
#define RT4_RAWMODEL_H

#include "jvm/jvm.h"
#include "rt4/Entity.h"

namespace rt4 {

class Js5;
class Model;
class ParticleSystem;
class SoftwareModel;
class TriangleNormal;
class VertexNormal;

class RawModel : public Entity {
public:
    static jvm::JArray<int> SIN;
    static jvm::JArray<int> COS;
    static jvm::JArray<int> mergedVertexTagsA;
    static jvm::JArray<int> mergedVertexTagsB;
    static int mergeGeneration;
    static int pickScreenY;
    static bool allowInput;
    jvm::JArray<int8_t> triangleAlpha;
    int16_t maxY{};
    jvm::JArray<int8_t> textureRotationY;
    jvm::JArray<int16_t> textureFacesM;
    jvm::JArray<int> triangleBones;
    int16_t minX{};
    jvm::JArray<int16_t> texturesScaleZ;
    jvm::JArray<int8_t> textureTransU;
    int16_t minY{};
    jvm::JArray<int16_t> triangleSources;
    jvm::JArray<jvm::JArray<int> > boneTriangles;
    jvm::JArray<int8_t> textureTypes;
    jvm::JArray<int16_t> triangleTextures;
    jvm::JArray<int8_t> triangleInfo;
    jvm::JArray<int> vertexBones;
    int texturedCount{};
    jvm::JArray<int> triangleVertexC;
    jvm::JArray<int> triangleVertexA;
    jvm::JArray<int8_t> triangleTextureIndex;
    jvm::JArray<int8_t> textureDirection;
    jvm::JArray<int8_t> textureTransV;
    jvm::JArray<int16_t> triangleColors;
    jvm::JArray<jvm::Ref<VertexNormal> > vertexNormals;
    int16_t maxX{};
    int16_t maxZ{};
    int16_t contrast{};
    jvm::JArray<int8_t> textureSpeed;
    jvm::JArray<int> triangleVertexB;
    int16_t ambient{};
    int16_t minZ{};
    jvm::JArray<int> vertexY;
    jvm::JArray<int16_t> texturesScaleY;
    jvm::JArray<jvm::Ref<VertexNormal> > mergedNormals;
    jvm::JArray<int16_t> textureFacesP;
    jvm::JArray<int> vertexX;
    jvm::JArray<jvm::Ref<TriangleNormal> > triangleNormals;
    jvm::JArray<int16_t> texturesScaleX;
    jvm::JArray<int8_t> trianglePriorities;
    jvm::JArray<jvm::JArray<int> > boneVertices;
    jvm::JArray<int16_t> textureFacesN;
    jvm::JArray<int> vertexZ;
    jvm::JArray<int16_t> vertexSources;
    bool boundsValid = false;
    int triangleCount = 0;
    int8_t priority = (int8_t)0;
    int vertexCount = 0;

    RawModel();
    explicit RawModel(jvm::JArray<int8_t> src);
    RawModel(int vertexCount, int triangleCount, int texturedTriangleCount);
    RawModel(jvm::JArray<jvm::Ref<RawModel> > models, int count);
    RawModel(jvm::Ref<RawModel> other, bool reuseVertices, bool reuseColors, bool reuseTextures, bool reuseNormals);
    virtual ~RawModel();

    using Entity::createModel;
    static int interpolateHeight(jvm::JArray<jvm::JArray<int> > heightmap, int fineX, int fineZ);
    static jvm::Ref<RawModel> create(jvm::Ref<Js5> archive, int id);
    void negateXz();
    void swapXz();
    void rotate(int theta);
    void calculateBounds();
    void resize(int x, int y, int z);
    virtual jvm::Ref<Entity> createModel() override;
    int addVertex(jvm::Ref<RawModel> m, int vertex, int16_t source);
    void alignToTerrain(jvm::JArray<jvm::JArray<int> > heightmap, int centerX, int baseHeight, int centerZ, int sizeX, int sizeZ);
    virtual void render(int yaw, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int offsetX, int offsetY, int offsetZ, int64_t key, int bitset, jvm::Ref<ParticleSystem> particleSystem) override;
    void calculateNormals();
    void retexture(int16_t src, int16_t dest);
    jvm::Ref<RawModel> placeOnTerrain(int orientation, int sizeParam, jvm::JArray<jvm::JArray<int> > heightmap, jvm::JArray<jvm::JArray<int> > heightmap2, int fineX, int baseHeight, int fineZ);
    jvm::Ref<SoftwareModel> createSoftwareModel(int ambient, int contrast);
    virtual void updateModel(int yaw, int x, int y, int z, int bitset) override;
    void translate(int x, int y, int z);
    void negateZAndReverseFaces();
    virtual bool canMerge() override;
    void decodeNew(jvm::JArray<int8_t> src);
    jvm::Ref<RawModel> shallowCopy();
    int addTriangle(int vertexA, int vertexB, int vertexC, int16_t color, int8_t alpha);
    void rotateX(int angle);
    void invalidate();
    jvm::Ref<Model> createModel(int ambient, int contrast, int lightX, int lightY, int lightZ);
    virtual int getMinY() override;
    void resetBones();
    virtual void mergeNormals(jvm::Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool markTriangles) override;
    void rotate256();
    void createBones();
    void rotateXYZ(int rotX, int rotY, int rotZ);
    int addOrReuseGroundVertex(int x, int z);
    void recolor(int16_t src, int16_t dest);
    void decodeOld(jvm::JArray<int8_t> src);
    void rotateCounterClockwiseXY();

    static void clinit();
};

} // namespace rt4

#endif
