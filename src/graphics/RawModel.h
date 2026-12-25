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
    static Array<int> SIN;
    static Array<int> COS;
    static Array<int> mergedVertexTagsA;
    static Array<int> mergedVertexTagsB;
    static int mergeGeneration;
    static int pickScreenY;
    static bool allowInput;
    Array<int8_t> triangleAlpha;
    int16_t maxY{};
    Array<int8_t> textureRotationY;
    Array<int16_t> textureFacesM;
    Array<int> triangleBones;
    int16_t minX{};
    Array<int16_t> texturesScaleZ;
    Array<int8_t> textureTransU;
    int16_t minY{};
    Array<int16_t> triangleSources;
    Array<Array<int>> boneTriangles;
    Array<int8_t> textureTypes;
    Array<int16_t> triangleTextures;
    Array<int8_t> triangleInfo;
    Array<int> vertexBones;
    int texturedCount{};
    Array<int> triangleVertexC;
    Array<int> triangleVertexA;
    Array<int8_t> triangleTextureIndex;
    Array<int8_t> textureDirection;
    Array<int8_t> textureTransV;
    Array<int16_t> triangleColors;
    Array<Ref<VertexNormal>> vertexNormals;
    int16_t maxX{};
    int16_t maxZ{};
    int16_t contrast{};
    Array<int8_t> textureSpeed;
    Array<int> triangleVertexB;
    int16_t ambient{};
    int16_t minZ{};
    Array<int> vertexY;
    Array<int16_t> texturesScaleY;
    Array<Ref<VertexNormal>> mergedNormals;
    Array<int16_t> textureFacesP;
    Array<int> vertexX;
    Array<Ref<TriangleNormal>> triangleNormals;
    Array<int16_t> texturesScaleX;
    Array<int8_t> trianglePriorities;
    Array<Array<int>> boneVertices;
    Array<int16_t> textureFacesN;
    Array<int> vertexZ;
    Array<int16_t> vertexSources;
    bool boundsValid = false;
    int triangleCount = 0;
    int8_t priority = (int8_t)0;
    int vertexCount = 0;

    RawModel();
    explicit RawModel(Array<int8_t> src);
    RawModel(int vertexCount, int triangleCount, int texturedTriangleCount);
    RawModel(Array<Ref<RawModel>> models, int count);
    RawModel(Ref<RawModel> other, bool reuseVertices, bool reuseColors, bool reuseTextures, bool reuseNormals);
    virtual ~RawModel();

    using Entity::createModel;
    static int interpolateHeight(Array<Array<int>> heightmap, int fineX, int fineZ);
    static Ref<RawModel> create(Ref<Js5> archive, int id);
    void negateXz();
    void swapXz();
    void rotate(int theta);
    void calculateBounds();
    void resize(int x, int y, int z);
    virtual Ref<Entity> createModel() override;
    int addVertex(Ref<RawModel> m, int vertex, int16_t source);
    void alignToTerrain(Array<Array<int>> heightmap, int centerX, int baseHeight, int centerZ, int sizeX, int sizeZ);
    virtual void render(int yaw, int sinPitch, int cosPitch, int sinYaw, int cosYaw, int offsetX, int offsetY, int offsetZ, int64_t key, int bitset, Ref<ParticleSystem> particleSystem) override;
    void calculateNormals();
    void retexture(int16_t src, int16_t dest);
    Ref<RawModel> placeOnTerrain(int orientation, int sizeParam, Array<Array<int>> heightmap, Array<Array<int>> heightmap2, int fineX, int baseHeight, int fineZ);
    Ref<SoftwareModel> createSoftwareModel(int ambient, int contrast);
    virtual void updateModel(int yaw, int x, int y, int z, int bitset) override;
    void translate(int x, int y, int z);
    void negateZAndReverseFaces();
    virtual bool canMerge() override;
    void decodeNew(Array<int8_t> src);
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
    void decodeOld(Array<int8_t> src);
    void rotateCounterClockwiseXY();

    static void clinit();
};

} // namespace rt4

#endif
