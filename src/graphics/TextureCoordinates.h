#ifndef RT4_TEXTURECOORDINATES_H
#define RT4_TEXTURECOORDINATES_H

#include <cstdint>
#include <vector>

#include "graphics/RawModel.h"

namespace rt4 {

// Works out where in its texture each corner of a triangle is, from the mappings of the model.
class TextureCoordinates {
public:
    struct Corners {
        float u[3] = {}, v[3] = {};
        // Of a picture that goes around the model, corners on the other side of the seam are moved by a
        // whole picture: 1 or 2 if that was done.
        int8_t moved[3] = {};
        int side = 0;  // of the cube
    };

    // Shapes fit around those of these triangles that use them.
    TextureCoordinates(const RawModel& model, const std::vector<int>& triangles);
    Corners of(int triangle) const;

private:
    struct Shape {
        int x = 0, y = 0, z = 0;  // the middle
        float matrix[9] = {};     // from there to the texture
    };
    struct Place {
        float x, y, z;
    };

    const RawModel& model_;
    std::vector<Shape> shapes_;

    static Place multiply(const float* matrix, int x, int y, int z);
    Corners onPlane(const TextureMapping& mapping, const int (&vertices)[3]) const;
};

} // namespace rt4

#endif
