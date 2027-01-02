#ifndef RT4_SOFTWAREMODEL_H
#define RT4_SOFTWAREMODEL_H

#include <memory>
#include <array>
#include <cstdint>
#include <map>

#include "core/Array.h"
#include "graphics/Model.h"

namespace rt4 {

class Client;
class RawModel;

// A model for the software renderer, which draws its triangles from back to front.
class SoftwareModel : public Model {
public:
    struct CopyTarget;  // what is changed for each frame, and used again

    // How triangles are sorted: by their exact depth, or (the usual way in SD) in the order they have
    // in the model where the depth is the same.

    SoftwareModel() : Model(false) {}
    SoftwareModel(Client& client, RawModel& model, int ambient, int contrast, int lightX, int lightY, int lightZ);
    SoftwareModel(const SoftwareModel& other) = default;  // shares everything

    virtual Ref<Model> copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    virtual Ref<Model> copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) override;
    Ref<SoftwareModel> joinedWith(const Ref<Model>& other) const;
    // Changed for the slope at x, y, z: a copy, or this one itself if that is allowed or it is flat there.
    Ref<SoftwareModel> onTerrain(int skew, int amount, const HeightMap& heights, const HeightMap* above, int x, int y, int z, bool mayChange);

    virtual void render(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int plane) override;
    void renderLeaning(Client& client, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int64_t key, int leanX, int leanZ);  // see View
    virtual void draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t key) override;
    void drawAsUnit(Client& client, const View& view, bool seeThrough) const;  // by Rasteriser::fillModels
    // Not in the original: a triangle as SceneSaver takes it. False if it is hidden. "p", "m" and "n" are vertices, too.
    struct ShownTriangle {
        int corners[3], colors[3];
        int alpha;    // 0 is opaque
        int texture;  // or -1
        int p, m, n;  // where the texture's corners are
    };
    bool getShown(int triangle, ShownTriangle& to) const;
    void getVertex(int vertex, int (&to)[3]) const;
    void getVertices(uint64_t* to) const;  // x, y, z and 0 of each, in 16 bits
    // Of what it is made. What has the same is the same model, but for its vertices if they move. Not if it is only for one picture.
    struct Identity {
        const void *triangles, *colors, *vertices, *alpha, *textures;  // vertices: null if they move
        bool operator==(const Identity& other) const { return triangles == other.triangles && colors == other.colors && vertices == other.vertices && alpha == other.alpha && textures == other.textures; }
    };
    // Of a model that moves only the kinds of transparency count, and not how strong it is.
    bool getIdentity(Client& client, Identity& to) const;  // false: for one picture
    Ref<SoftwareModel> keptForIdentity() const;            // so that nothing else gets the same
    void drawWithoutPerspective(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int zoom);

    // Not in the original: makes it smaller, for one that stands on the map and is only rendered from now on. What several
    // models share is shared again.
    struct Packing {
        std::map<std::array<const void*, 3>, Array<int16_t>> vertices;
        std::map<std::array<const void*, 3>, Array<uint16_t>> colors;
    };
    void pack(Packing& packing);
    bool isPacked() const { return packedVertices_ || packedToMove_; }
    Ref<SoftwareModel> unpacked() const;  // a copy, or this one. The colours can't be changed any more.

    // The same for one that is only used by way of copyForLoc and the like, such as a body: it can be animated in every way.
    void packToMove();

private:
    friend class ModelPool;
    enum : int { FLAT = -1, HIDDEN = -2 };  // instead of a colour C

    // The corners of the textures; see TextureMapping, of which this renderer does only the FLAT type.
    struct TexturePlane {
        int p, m, n;
    };

    Array<uint16_t> triangleA_, triangleB_, triangleC_;
    // At each corner. With a texture, how light it is; else a colour, and above it (from bit 17) the
    // light that fell on it, to change the colour later.
    Array<int> colorA_, colorB_, colorC_;
    Array<int8_t> priorities_;  // missing: all the same
    int8_t priority_ = 0;
    Array<int8_t> trianglePlanes_;  // -1: the texture's corners are the triangle's
    Array<TexturePlane> planes_;
    bool shadesOutdated_ = false;
    bool isForOnePicture_ = false;  // not in the original: put together for it

    // Of a packed one, instead of the vertices and the colours: x, y and z of each vertex; the three colours of each triangle,
    // without the light, and if there are others than smooth ones two bits for each: 1 is FLAT, 2 is HIDDEN.
    Array<int16_t> packedVertices_;
    Array<uint16_t> packedColors_;

    // Of one packed to move, instead of the vertices and the colours
    struct PackedToMove : Object {
        // Instead of the light on a FLAT triangle, which has 15 bits
        enum : int16_t { OF_VERTICES = INT16_MIN, NOTHING, BLACK };

        Array<uint64_t> vertices;  // x, y, z and 0 of each, in 16 bits
        Array<int16_t> lights;     // on each vertex
        Array<int16_t> flats;      // of each triangle, or missing if all have the lights of their vertices
    };
    Ref<PackedToMove> packedToMove_;
    Ref<PackedToMove> lateColors_;  // of a copy: it has none yet, as they are only needed by drawAsUnit (see needColors)
    void needColors() const;

    void unpackVertices(int* x, int* y, int* z) const;
    void unpackColors(const PackedToMove& from, int* a, int* b, int* c) const;
    void needUnpacked() const;
    int kindOf(int triangle) const {  // FLAT, HIDDEN or something else
        if (!packedColors_) return colorC_[triangle];
        const int kinds = triangleCount * 3;
        return packedColors_.length() == kinds ? 0 : -(packedColors_[kinds + triangle / 8] >> triangle % 8 * 2 & 3);
    }

    Ref<Model> copyTo(CopyTarget& target, bool shareAlpha, bool shareColors, bool toShow = false) const;  // toShow: leaves out what only is needed for more than animating it and giving it to Rasteriser::taker

    virtual void colorsChanged() override { shadesOutdated_ = true; }
    virtual void finishAnimation() override;

    void turnForDrawing(Client& client, int yaw, int roll, int pitch, int x, int y, int z) const;
    bool project(Client& client, const View& view) const;  // sets the vertices; true if some are behind the camera
    void copyColorsForUnit();
    void handOver(Client& client, const View& view, int64_t key, bool picks);
    void drawTriangles(Client& client, int64_t key, bool picks, int depthOffset, int maxDepth, bool mayBeBehind) const;
    void drawSorted(Client& client) const;
    void drawTriangle(Client& client, int triangle) const;
};

// What the ones that are drawn or made share while that is done
class SoftwareModelWork {
public:
    SoftwareModelWork();
    ~SoftwareModelWork();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;
};

} // namespace rt4

#endif
