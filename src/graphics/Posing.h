// How the parts of a model are moved. It is apart from Model so that the test program for a PlayStation 2 (ps2/) can be built
// with the same code, and needs nothing of the client.
#ifndef RT4_POSING_H
#define RT4_POSING_H

#include <cstdint>

#include "core/Arithmetic.h"
#include "core/UniqueArray.h"
#include "graphics/ModelPivot.h"

namespace rt4 {
namespace posing {

enum : int { ALL_PARTS = 65535 };

struct Body {
    int *x, *y, *z;          // of each vertex
    const uint16_t* bones;   // the block of a BoneGroups
    const int16_t* sources;  // Model::vertexSources
};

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
// Calls it with the number of every vertex of these bones that is part of a model in the mask.
template <typename Function>
void forVertices(const Body& body, ArrayView<const uint8_t> bones, int mask, Function function) {
    const int16_t* const sources = mask == ALL_PARTS ? nullptr : body.sources;
    const int count = body.bones[0];
    const uint16_t* const all = body.bones + 2 + count;
    for (const int bone : bones) {
        if (bone >= count) continue;
        const uint16_t* const end = all + body.bones[2 + bone];
        for (const uint16_t* vertex = all + body.bones[1 + bone]; vertex < end; vertex++) {
            if (!sources || (mask & sources[*vertex]) != 0) function((int)*vertex);
        }
    }
}

// ORIGIN, MOVE, ROTATE or SCALE of these bones. matrix (or null) is how the part was put on the model. bits: how many of the
// numbers are behind the point, as in a GlModel, which also rounds in its own way.
void transform(const Body& body, ModelPivot& pivot, int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix, int bits);

} // namespace posing
} // namespace rt4

#endif
