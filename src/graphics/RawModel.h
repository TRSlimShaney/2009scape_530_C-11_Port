#ifndef RT4_RAWMODEL_H
#define RT4_RAWMODEL_H

#include <cstdint>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/Mesh.h"

namespace rt4 {

class Client;
class Js5;
class MediaBytes;
class Model;
class SoftwareModel;

// The sum of the directions of the faces around a vertex, or the direction of one face.
struct Normal {
    int x = 0, y = 0, z = 0;
    int faces = 0;

    void add(const Normal& other) {
        x += other.x;
        y += other.y;
        z += other.z;
        faces += other.faces;
    }
};

// How a texture is put on the triangles that refer to it.
struct TextureMapping {
    enum Type : int8_t { FLAT, CYLINDER, CUBE, SPHERE };

    int8_t type = FLAT;
    int16_t p = 0, m = 0, n = 0;  // FLAT: the vertices at its corners. Others: the direction of its axis
    int16_t scaleX = 0, scaleY = 0, scaleZ = 0;
    int8_t rotation = 0;   // around the axis
    int8_t direction = 0;  // quarter turns of the picture
    int8_t shift = 0;
    int8_t shiftU = 0, shiftV = 0;  // CUBE only
};

// A model as it is in the cache, before light falls on it.
class RawModel : public Mesh {
public:
    enum TriangleType : int8_t { SMOOTH, FLAT, HIDDEN, BLACK };

    // An array is missing when no vertex or triangle has a value of its own.
    Array<int> vertexBones;
    Array<int16_t> vertexSources;  // the models it was put together from that have the vertex, a bit each
    Array<uint16_t> triangleA, triangleB, triangleC;
    Array<int8_t> triangleTypes;
    Array<int8_t> trianglePriorities;
    int8_t priority = 0;  // of all triangles, if they have none of their own
    Array<int8_t> triangleAlpha;
    Array<int16_t> triangleColors;
    Array<int16_t> triangleTextures;
    Array<int8_t> triangleMappings;  // -1 if the triangle's own corners are the texture's
    Array<int> triangleBones;
    Array<int16_t> triangleSources;
    Array<TextureMapping> mappings;

    Array<Normal> vertexNormals;    // see calculateNormals
    Array<Normal> mergedNormals;    // the same with those of models that touch this one; missing if none do
    Array<Normal> triangleNormals;  // of the FLAT triangles
    int16_t ambient = 0;
    int16_t contrast = 0;

    explicit RawModel(const Array<int8_t>& bytes);
    RawModel(int maxVertices, int maxTriangles);  // empty, for addTriangle
    RawModel(ArrayView<const Ref<RawModel>> models, int count);  // put together; some may be null
    RawModel(const RawModel& other) = default;  // shares everything

    static Ref<RawModel> create(Js5& archive, int id);  // null if it isn't there (yet)
    // Not in the original: as it is kept in MediaFiles.
    explicit RawModel(MediaBytes& from) { exchange(from); }
    bool canBeKept() const;
    void exchange(MediaBytes& with);

    // A copy that has its own of what is going to change.
    Ref<RawModel> copy(bool shareVertices, bool shareColors, bool shareTextures) const;
    Ref<RawModel> copyForMerging() const;
    Ref<RawModel> copyOnTerrain(int skew, int amount, const HeightMap& heights, const HeightMap* above, int x, int y, int z);

    int addGroundVertex(int x, int z);  // or the one that is there already
    void addTriangle(int a, int b, int c, int16_t color, int8_t alpha);
    void mirrorZ();
    void recolor(int16_t from, int16_t to);
    void retexture(int16_t from, int16_t to);
    void removeBones();
    virtual void verticesChanged() override;

    void calculateNormals();
    virtual bool canMerge() override { return true; }
    virtual void mergeNormals(Client& client, Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool hideShared) override;

    // Lit from this direction, for the current renderer
    Ref<Model> createModel(Client& client, int ambient, int contrast, int lightX, int lightY, int lightZ);
    virtual Ref<Entity> createModel(Client& client) override;
    Ref<SoftwareModel> createSoftwareModel(Client& client, int ambient, int contrast);

    // It is only drawn after createModel.
    virtual void updateModel(Client& client, int, int, int, int, int) override {}
    virtual void render(Client& client, int, int, int, int, int, int, int, int, int64_t, int) override {}

private:
    void decode(const Array<int8_t>& bytes);
    void decodeOld(const Array<int8_t>& bytes);
    class Places;
    int addVertex(Places& places, const RawModel& from, int vertex, int16_t source);
};

} // namespace rt4

#endif
