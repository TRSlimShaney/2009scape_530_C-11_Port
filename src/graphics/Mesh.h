#ifndef RT4_MESH_H
#define RT4_MESH_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/Grid.h"
#include "world/Entity.h"

namespace rt4 {

// Heights of the corners of the tiles, by x and z. The higher up, the lower the number.
typedef Grid<int> HeightMap;

// How an object stands on a slope, from the config of the object.
namespace hillskew {
enum : int {
    NONE = 0,
    FOLLOW = 1,          // every vertex moves with the ground below it
    FOLLOW_AT_FOOT = 2,  // less so higher up, down to not at all
    TILT = 3,            // leans as a whole
    HANG = 4,            // follows the level above
    STRETCH = 5          // reaches from the ground to the level above
};
}

// The box around a model, and how far its vertices are from the middle.
struct Bounds : Object {
    bool valid = false;
    int16_t minX = 0, maxX = 0, minY = 0, maxY = 0, minZ = 0, maxZ = 0;
    int16_t radius = 0;  // seen from above
    int16_t reach = 0;   // in every direction
};

// Vertices with triangles between them, before (RawModel) or after (Model) it is lit. An angle is in
// parts of 2048 of a circle, and 128 is the size of a tile.
class Mesh : public Entity {
public:
    int vertexCount = 0;
    int triangleCount = 0;
    // The arrays may be longer than the counts, and may be shared with other models.
    Array<int> vertexX, vertexY, vertexZ;
    // Not in the original: a copy of a model for a console's vector unit has its vertices as that takes them, in packedToShow,
    // and nothing of use in the three arrays until this was called. Mesh and Model do so by themselves.
    void needVertices() const { if (isPackedToShow_) unpackToShow(); }
    // Not in the original: a model as it was moved, to be shown again. Only of one with packedToShow.
    struct Kept {
        std::vector<uint64_t> vertices;
        Bounds bounds;
    };
    void keep(Kept& to);
    void showAgain(const Kept& from);
    const uint64_t* packedToShow() const { return isPackedToShow_ ? packedToShow_.data() : nullptr; }  // x, y, z and 0 of each, in 16 bits

    void rotateX(int angle);
    void rotateY(int angle);
    void rotateZ(int angle);
    void rotateClockwise();  // quarter turns, seen from above
    void rotateCounterClockwise();
    void rotate180();
    void translate(int x, int y, int z);
    virtual void resize(int scaleX, int scaleY, int scaleZ);  // 128 keeps the size

    const Bounds& bounds();
    const Bounds& lastBounds() const { return *bounds_; }  // even if they aren't valid any more
    virtual int getMinY() override { return bounds().minY; }

    // Has to be called after changing vertices from outside.
    virtual void verticesChanged() { bounds_->valid = false; }

    // Leans it the way the ground does below an area of this size.
    void tiltToTerrain(const HeightMap& heights, int x, int y, int z, int sizeX, int sizeZ);

protected:
    Ref<Bounds> bounds_ = makeRef<Bounds>();
    Array<uint64_t> packedToShow_;
    mutable bool isPackedToShow_ = false;

    Mesh() = default;
    Mesh(const Mesh& other);  // shares the vertices

    // Whether a model at x, y, z with these bounds is to be changed for the slope there: false if it
    // is flat, or part of the model is off the map.
    static bool isOnSlope(int skew, const Bounds& bounds, const HeightMap& heights, const HeightMap* above, int x, int y, int z);
    // Sets vertexY to fromY changed for the slope, for all kinds except TILT.
    void skewToTerrain(int skew, int amount, const Bounds& bounds, const Array<int>& fromY, const HeightMap& heights, const HeightMap* above, int x, int y, int z);

private:
    void unpackToShow() const;
};

} // namespace rt4

#endif
