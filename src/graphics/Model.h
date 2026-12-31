#ifndef RT4_MODEL_H
#define RT4_MODEL_H

#include <cstdint>
#include <vector>

#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "graphics/Mesh.h"

namespace rt4 {

class Client;
class AnimFrameset;

// The vertices or triangles of each bone. They are in one block, which begins with how many bones there are and where each
// begins (and the last ends): a model of a player has hundreds.
class BoneGroups {
public:
    BoneGroups() {}
    BoneGroups(std::nullptr_t) {}
    BoneGroups(ArrayView<const int> bones, int count);  // the bone of each

    int length() const { return data_[0]; }
    ArrayView<const uint16_t> operator[](int bone) const {
        const uint16_t* const data = data_.data();
        const int first = data[1 + bone], end = data[2 + bone];
        return ArrayView<const uint16_t>(data + 2 + data[0] + first, end > first ? end - first : 0);
    }
    bool operator==(std::nullptr_t) const { return data_ == nullptr; }
    explicit operator bool() const { return (bool)data_; }

private:
    Array<uint16_t> data_;
};

// A lit model that can be moved and drawn, for the software renderer (SoftwareModel) or OpenGL
// (GlModel).
class Model : public Mesh {
public:
    // Finding out what is under the pointer: while pickEnabled, drawing a model that covers the point
    // adds its key to "picked".

    bool pickable = false;  // the box around it is good enough, no matter where the triangles are
    // By the number of the bone (the groups of an AnimBase refer to these). Missing if it has none.
    BoneGroups boneVertices, boneTriangles;
    Array<int16_t> vertexSources, triangleSources;  // see RawModel; missing if it wasn't put together
    Array<int8_t> triangleAlpha;  // 0 is opaque
    Array<int16_t> triangleColors, triangleTextures;

    // A copy to animate, in memory that is used again for the next one from the same function: only
    // one at a time. What is shared must not be changed.
    virtual Ref<Model> copyForLoc(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) = 0;
    virtual Ref<Model> copyForEntity(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) = 0;
    virtual Ref<Model> copyForAnimation(Client& client, bool shareAlpha, bool shareColors, bool shareNormals) = 0;

    virtual void turnQuarters(int clockwise, bool turnNormals);  // see turnNormals below

    // Between two frames when frameset2 isn't null, "time" of "duration" after the first.
    // turnNormals: the light on it follows, where the renderer can do that.
    void applyAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, bool turnNormals);
    // Only for the parts in the mask; matrix (or null) is how the part was put on the model.
    void applyMaskedAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, int partMask, bool turnNormals, ArrayView<const int> matrix);
    // Two at once: "second" tells which transformations come from the second animation.
    void applyDualAnimation(Client& client, const Ref<AnimFrameset>& framesetA1, int frameA1, const Ref<AnimFrameset>& framesetA2, int frameA2, int timeA, int durationA,
                            const Ref<AnimFrameset>& framesetB1, int frameB1, const Ref<AnimFrameset>& framesetB2, int frameB2, int timeB, int durationB,
                            ArrayView<const bool> second, bool turnNormals);
    // What the shadow below an entity does of the entity's animation.
    void applyShadowAnimation(Client& client, const Ref<AnimFrameset>& frameset, int frame);

    // In front of the camera and not in the scene, with its middle at x, y, z.
    virtual void draw(Client& client, int yaw, int roll, int pitch, int x, int y, int z, int64_t key) = 0;
    virtual void updateModel(Client& client, int, int, int, int, int) override {}

protected:
    const bool gl_;  // a GlModel, which is animated in sixteenths and differs in some details

    explicit Model(bool gl) : gl_(gl) {}
    Model(const Model& other) = default;

    virtual void alphaChanged() {}
    virtual void colorsChanged() {}
    virtual void finishAnimation();

    // Around the z axis, then x, then y
    class Rotation {
    public:
        Rotation(int angleX, int angleY, int angleZ);
        template <typename T>
        void apply(T& x, T& y, T& z) const {
            if (hasZ_) turn(x, y, sinZ_, cosZ_);
            if (hasX_) turn(z, y, sinX_, cosX_);
            if (hasY_) turn(x, z, sinY_, cosY_);
        }

    private:
        bool hasX_, hasY_, hasZ_;
        int sinX_, cosX_, sinY_, cosY_, sinZ_, cosZ_;

        template <typename T>
        static void turn(T& a, T& b, int sin, int cos) {
            const int turned = (Wrapping(b) * sin + Wrapping(a) * cos + 32767) >> 16;
            b = (T)(int)((Wrapping(b) * cos + 32767 - Wrapping(a) * sin) >> 16);
            a = (T)turned;
        }
    };
    virtual void turnNormals(ArrayView<const uint8_t>, int, const Rotation&) {}

    enum : int { ALL_PARTS = 65535 };
    // Calls it with the number of every vertex of these bones that is part of a model in the mask.
    template <typename Function>
    void forVertices(ArrayView<const uint8_t> bones, int mask, Function function) const {
        const int16_t* const sources = mask == ALL_PARTS ? nullptr : vertexSources.data();
        for (const int bone : bones) {
            if (bone >= boneVertices.length()) continue;
            for (const int vertex : boneVertices[bone]) {
                if (!sources || (mask & sources[vertex]) != 0) function(vertex);
            }
        }
    }

    // Where the model is on the screen
    struct View {
        bool isTurned;
        int yawSin, yawCos;
        int pitchSin, pitchCos, cameraYawSin, cameraYawCos;
        int x, y, z;
        int depth;              // of its middle, from the camera
        int nearest, farthest;  // depth of the box around it
        int zoom;               // Rasteriser's

        // From a place in the model to one seen from the camera
        void apply(int& vx, int& vy, int& vz) const {
            if (isTurned) {
                const Wrapping fromX = vx, fromZ = vz;
                vz = (fromZ * yawCos - fromX * yawSin) >> 16;
                vx = (fromZ * yawSin + fromX * yawCos) >> 16;
            }
            const Wrapping fromX = vx + x, fromY = vy + y, fromZ = vz + z;
            vx = (fromZ * cameraYawSin + fromX * cameraYawCos) >> 16;
            const Wrapping ahead = (fromZ * cameraYawCos - fromX * cameraYawSin) >> 16;
            vy = (fromY * pitchCos - ahead * pitchSin) >> 16;
            vz = (fromY * pitchSin + ahead * pitchCos) >> 16;
            if (zoom == 256) return;
            vx = vx * zoom >> 8;
            vy = vy * zoom >> 8;
        }
    };
    // Sets the view. False if nothing of the model can be on the screen. mayPick: whether the pointer
    // is inside the box around it.
    bool isVisible(Client& client, View& view, bool& mayPick, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int maxDepth, bool wantsPick);
    static bool isNearTriangle(int x, int y, int xA, int yA, int xB, int yB, int xC, int yC);

private:

    struct Frames;
    bool startAnimation(Client& client);
    void applyFrames(Client& client, const Frames& frames, ArrayView<const bool> filter, bool filterValue, bool turnNormals, int partMask, ArrayView<const int> matrix);
    void transform(Client& client, int type, ArrayView<const uint8_t> bones, int x, int y, int z, bool turnNormals, int mask, ArrayView<const int> matrix);
    void transformAll(Client& client, int type, int x, int y, int z);
    void transformByMatrix(Client& client, int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix);
    template <typename Function> bool forTriangles(ArrayView<const uint8_t> bones, int mask, Function function) const;
    void addAlpha(int triangle, int amount);
    void addColor(int triangle, int hue, int saturation, int lightness);
};

} // namespace rt4

#endif
