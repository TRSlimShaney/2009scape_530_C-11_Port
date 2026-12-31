#ifndef RT4_GLMODEL_H
#define RT4_GLMODEL_H

#include <memory>
#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "graphics/GlModelArrays.h"
#include "graphics/Model.h"

namespace rt4 {

class Client;
class GlBuffer;
class GlVertexBufferObject;
class RawModel;
class SoftwareIndexedSprite;

// A model for OpenGL. Its vertices are copied for every colour and direction they are seen with
// ("corners"), since OpenGL wants one of each per vertex.
//
// What is drawn is in buffers, made from the arrays when it is first drawn, and again when they are
// marked as no longer valid. A model that doesn't change any more can do without the arrays then.
class GlModel : public Model {
public:
    static void resetCopyTargets(Client& client);  // for a new OpenGL context

    explicit GlModel(Client& client);
    GlModel(Client& client, RawModel& model, int ambient, int contrast, bool sortsByPriority);
    virtual ~GlModel();

    bool isMergeable = false;  // see mergeNormals

    // What a copy won't have in common with this model, so that it needs its own
    struct Changes {
        bool horizontal = false;  // the places of vertices
        bool vertical = false;
        bool colors = false;
        bool textures = false;
        bool triangles = false;
        bool normals = false;
        bool merges = false;  // the normals will be, later on
        bool ambient = false;
        bool contrast = false;
    };
    Ref<GlModel> copyWith(Client& client, const Changes& changes) const;
    virtual Ref<Model> copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;

    virtual void turnQuarters(int clockwise, bool turnNormals) override;
    void rotateEighth();  // with the normals
    void mirrorZ();
    virtual void resize(int scaleX, int scaleY, int scaleZ) override;
    void recolor(int16_t from, int16_t to);
    void retexture(Client& client, int16_t from, int16_t to);
    int ambient() const { return ambient_; }
    int contrast() const { return contrast_; }
    void setAmbient(int ambient);
    void setContrast(int contrast);
    // original: the bounds from before it was animated
    void putOnTerrain(int skew, int amount, const Bounds& original, const HeightMap& heights, const HeightMap* above, int x, int y, int z);
    void createBones();
    virtual void verticesChanged() override;

    virtual bool canMerge() override;
    virtual void mergeNormals(Client& client, Ref<Entity> other, int offsetX, int offsetY, int offsetZ, bool hideShared) override;
    virtual Ref<Entity> createModel(Client& client) override;  // when merging is done

    enum Part : int { VERTICES = 1, COLORS = 2, NORMALS = 4, TEXTURE_COORDINATES = 8, TRIANGLES = 16, BONES = 32 };
    // Lets go of these arrays, and of the texture coordinates in any case, once they are in buffers.
    // now: without waiting for it to be drawn. What is let go can't be changed any more.
    void release(Client& client, int parts, bool now);

    // Not in the original: makes one smaller that is only used by way of copyForEntity and the like, such as a body.
    void packToMove();

    // Its shadow on the ground, from the light of the area, in eighths; in this sprite if it is large
    // enough.
    Ref<SoftwareIndexedSprite> createShadow(Client& client, const Ref<SoftwareIndexedSprite>& reusable);
    virtual void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int plane) override;
    virtual void draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t key) override;

private:
    struct Normals {
        Array<int16_t> x, y, z;
        // How many faces they are the sum of; 0 for one face alone. Without lighting by OpenGL, this
        // becomes -1 - the light on it when that is worked out.
        Array<int16_t> faces;

        Normals clone() const;
        void add(int corner, const Normals& other, int otherCorner);
    };

    int cornerCount_ = 0;
    // The corners of vertex i are in vertexCorners_, plus 1, from vertexStarts_[i] on; up to a 0 or the
    // start of the next.
    Array<uint16_t> vertexStarts_;
    Array<int16_t> vertexCorners_;
    Array<int16_t> packedVertices_;  // x, y and z of each instead of those of Mesh, in one that is only used by way of copyForEntity
    Array<int16_t> triangleA_, triangleB_, triangleC_;
    Array<int> textureStarts_;  // the first triangle of each run with the same texture, and the end
    Array<float> cornerU_, cornerV_;
    Normals normals_, mergedNormals_;
    Array<int> vertexBones_, triangleBones_;  // until createBones
    int16_t ambient_ = 0;
    int16_t contrast_ = 0;

    Ref<GlBuffer> vertexBuffer_, colorBuffer_, textureBuffer_, indexBuffer_;
    Ref<GlBuffer> normalBuffer_;  // only with lighting by OpenGL
    Ref<GlVertexBufferObject> streamed_;
    GlModelArrays arrays_;
    int streamedParts_ = 0;  // of a copy that is changed for each frame
    int releasedParts_ = 0;  // after it is next drawn

    struct CopyTarget {
        explicit CopyTarget(Client& client);
        Ref<GlModel> model;
        Array<int8_t> alpha;
        Array<int16_t> colors;
        Normals normals;
        Ref<GlBuffer> vertexBuffer;
        Ref<GlBuffer> colorBuffer;
        Ref<GlBuffer> normalBuffer;
    };
    friend struct GlModelCopies;
    Ref<Model> copyTo(Client& client, CopyTarget& target, bool shareAlpha, bool shareColors, bool shareNormals) const;

    virtual void alphaChanged() override;
    virtual void colorsChanged() override;
    virtual void turnNormals(ArrayView<const uint8_t> bones, int mask, const Rotation& rotation) override;
    void normalsChanged();

    template <typename Function> void forCorners(int vertex, Function function) const;
    int cornerWithNormal(int vertex) const;
    int addCorner(int start, int64_t kind, std::vector<int16_t>& corners, std::vector<int64_t>& kinds);
    int invalidParts() const;
    void forget(int parts);
    void pack(Client& client, int parts, bool stream);
    void packColors(Client& client, uint8_t* bytes);
    int lightOn(int corner, int lightX, int lightY, int lightZ, int ambient, int strength);
    void packTriangles(Client& client);
    void pickTriangles(Client& client, const View& view, int64_t key) const;
    void drawBuffers(Client& client);
};

// What the models that change in every frame are copied to
struct GlModelCopies {
    explicit GlModelCopies(Client& client);

    GlModel::CopyTarget loc, entity, animation;
};

// What the ones that are drawn or made share while that is done
class GlModelWork {
public:
    GlModelWork();
    ~GlModelWork();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
