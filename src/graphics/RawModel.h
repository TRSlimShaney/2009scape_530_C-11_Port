#ifndef RT4_RAWMODEL_H
#define RT4_RAWMODEL_H

#include "jvm/jvm.h"
#include "world/Entity.h"

namespace rt4 {

class Js5;
class Model;
class ParticleSystem;
class SoftwareModel;
class TriangleNormal;
class VertexNormal;

class RawModel : public Entity {
public:
    static JArray<int> SIN;
    static JArray<int> COS;
    static JArray<int> mergedVertexTagsA;
    static JArray<int> mergedVertexTagsB;
    static int mergeGeneration;
    static int pickScreenY;
    static bool allowInput;
    JArray<int8_t> triangleAlpha;
    int16_t maxY{};
    JArray<int8_t> textureRotationY;
    JArray<int16_t> textureFacesM;
    JArray<int> triangleBones;
    int16_t minX{};
    JArray<int16_t> texturesScaleZ;
    JArray<int8_t> textureTransU;
    int16_t minY{};
    JArray<int16_t> triangleSources;
    JArray<JArray<int>> boneTriangles;
    JArray<int8_t> textureTypes;
    JArray<int16_t> triangleTextures;
    JArray<int8_t> triangleInfo;
    JArray<int> vertexBones;
    int texturedCount{};
    JArray<int> triangleVertexC;
    JArray<int> triangleVertexA;
    JArray<int8_t> triangleTextureIndex;
    JArray<int8_t> textureDirection;
    JArray<int8_t> textureTransV;
    JArray<int16_t> triangleColors;
    JArray<Ref<VertexNormal>> vertexNormals;
    int16_t maxX{};
    int16_t maxZ{};
    int16_t contrast{};
    JArray<int8_t> textureSpeed;
    JArray<int> triangleVertexB;
    int16_t ambient{};
    int16_t minZ{};
    JArray<int> vertexY;
    JArray<int16_t> texturesScaleY;
    JArray<Ref<VertexNormal>> mergedNormals;
    JArray<int16_t> textureFacesP;
    JArray<int> vertexX;
    JArray<Ref<TriangleNormal>> triangleNormals;
    JArray<int16_t> texturesScaleX;
    JArray<int8_t> trianglePriorities;
    JArray<JArray<int>> boneVertices;
    JArray<int16_t> textureFacesN;
    JArray<int> vertexZ;
    JArray<int16_t> vertexSources;
    bool boundsValid = false;
    int triangleCount = 0;
    int8_t priority = (int8_t)0;
    int vertexCount = 0;

    RawModel();
    explicit RawModel(JArray<int8_t> src);
    RawModel(int vertexCount, int triangleCount, int texturedTriangleCount);
    RawModel(JArray<Ref<RawModel>> models, int count);
    RawModel(Ref<RawModel> other, bool reuseVertices, bool reuseColors, bool reuseTextures, bool reuseNormals);
    virtual ~RawModel();

    using Entity::createModel;
    static int interpolateHeight(JArray<JArray<int>> heightmap, int fineX, int fineZ);
    static Ref<RawModel> create(Ref<Js5> archive, int id);
    void negateXz();
    void swapXz();
    void rotate(int theta);
    void calculateBounds();
    void resize(int x, int y, int z);
    virtual Ref<Entity> createModel() override;
    int addVertex(Ref<RawModel> m, int vertex, int16_t source);
    void alignToTerrain(JArray<JArray<int>> heightmap, int centerX, int baseHeight, int centerZ, int sizeX, int sizeZ);
    virtual void render(int yaw, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int offsetX, int offsetY, int offsetZ, int64_t key, int bitset, Ref<ParticleSystem> particleSystem) override;
    void calculateNormals();
    void retexture(int16_t src, int16_t dest);
    Ref<RawModel> placeOnTerrain(int orientation, int sizeParam, JArray<JArray<int>> heightmap, JArray<JArray<int>> heightmap2, int fineX, int baseHeight, int fineZ);
    Ref<SoftwareModel> createSoftwareModel(int ambient, int contrast);
    virtual void updateModel(int yaw, int x, int y, int z, int bitset) override;
    void translate(int x, int y, int z);
    void negateZAndReverseFaces();
    virtual bool canMerge() override;
    void decodeNew(JArray<int8_t> src);
    Ref<RawModel> shallowCopy();
    int addTriangle(int vertexA, int vertexB, int vertexC, int16_t color, int8_t alpha);
    void rotateX(int angle);
    void invalidate();
    Ref<Model> createModel(int ambient, int contrast, int lightX, int lightY, int lightZ);
    virtual int getMinY() override;
    void resetBones();
    virtual void mergeNormals(Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool markTriangles) override;
    void rotate256();
    void createBones();
    void rotateXYZ(int rotX, int rotY, int rotZ);
    int addOrReuseGroundVertex(int x, int z);
    void recolor(int16_t src, int16_t dest);
    void decodeOld(JArray<int8_t> src);
    void rotateCounterClockwiseXY();

    static void clinit();
};

} // namespace rt4

#endif
