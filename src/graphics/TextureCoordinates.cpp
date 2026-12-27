#include "graphics/TextureCoordinates.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdint>

#include "core/Array.h"

namespace rt4 {

namespace {

const float PI = 3.1415927f;
const float TWO_PI = 6.2831855f;

float unsignedPart(float whole, int16_t value) { return whole / (float)(value & 0xFFFF); }

void setMatrix(float (&matrix)[9], const TextureMapping& mapping, float scaleX, float scaleY, float scaleZ) {
    const float angle = (float)(mapping.rotation & 0xFF) * 0.024543693f;  // 256 to a circle
    const float cos = (float)std::cos((double)angle), sin = (float)std::sin((double)angle);
    const float turn[9] = {cos, 0.0f, sin, 0.0f, 1.0f, 0.0f, -sin, 0.0f, cos};
    std::copy(turn, turn + 9, matrix);

    // The axis leans from straight up to (p, m, n).
    const float up = (float)mapping.m / 32767.0f;
    const float length = (float)std::sqrt((double)(mapping.p * mapping.p + mapping.n * mapping.n));
    if (length != 0.0f || up != 0.0f) {
        const float side = -(float)std::sqrt((double)(1.0f - up * up));
        const float rest = 1.0f - up;
        float x = 1.0f, z = 0.0f;
        if (length != 0.0f) {
            x = (float)-mapping.n / length;
            z = (float)mapping.p / length;
        }
        const float lean[9] = {up + x * x * rest, z * side, z * x * rest, -z * side, up, x * side, x * z * rest, -x * side, up + z * z * rest};
        for (int row = 0; row < 3; row++) {
            for (int column = 0; column < 3; column++) {
                matrix[row * 3 + column] = turn[row * 3] * lean[column] + turn[row * 3 + 1] * lean[3 + column] + turn[row * 3 + 2] * lean[6 + column];
            }
        }
    }
    const float scales[3] = {scaleX, scaleY, scaleZ};
    for (int i = 0; i < 9; i++) matrix[i] *= scales[i / 3];
}

void setMatrix(float (&matrix)[9], const TextureMapping& mapping) {
    if (mapping.type == TextureMapping::CYLINDER) {
        float scaleX = 1.0f, scaleZ = 1.0f;
        if (mapping.scaleX > 0) scaleZ = (float)mapping.scaleX / 1024.0f;
        else if (mapping.scaleX < 0) scaleX = (float)-mapping.scaleX / 1024.0f;
        setMatrix(matrix, mapping, scaleX, unsignedPart(64.0f, mapping.scaleY), scaleZ);
    } else if (mapping.type == TextureMapping::CUBE) {
        setMatrix(matrix, mapping, unsignedPart(64.0f, mapping.scaleX), unsignedPart(64.0f, mapping.scaleY), unsignedPart(64.0f, mapping.scaleZ));
    } else {
        setMatrix(matrix, mapping, (float)mapping.scaleX / 1024.0f, (float)mapping.scaleY / 1024.0f, (float)mapping.scaleZ / 1024.0f);
    }
}

void turnPicture(int direction, float& u, float& v) {
    const float oldU = u;
    if (direction == 1) {
        u = -v;
        v = oldU;
    } else if (direction == 2) {
        u = -u;
        v = -v;
    } else if (direction == 3) {
        u = v;
        v = -oldU;
    }
}

int8_t moveAcrossSeam(float& value, float first, float picture) {
    if (value - first > picture / 2.0f) {
        value -= picture;
        return 1;
    }
    if (first - value > picture / 2.0f) {
        value += picture;
        return 2;
    }
    return 0;
}

// The side of a cube that faces this way: 0 to 5 for y, -y, z, -z, x, -x
int sideOfCube(float x, float y, float z) {
    const float sizeX = std::fabs(x), sizeY = std::fabs(y), sizeZ = std::fabs(z);
    if (sizeY > sizeX && sizeY > sizeZ) return y > 0.0f ? 0 : 1;
    if (sizeZ > sizeX && sizeZ > sizeY) return z > 0.0f ? 2 : 3;
    return x > 0.0f ? 4 : 5;
}

struct Vector {
    float x, y, z;
};

Vector cross(const Vector& a, const Vector& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float dot(const Vector& a, const Vector& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

} // namespace

TextureCoordinates::TextureCoordinates(const RawModel& model, const std::vector<int>& triangles) : model_(model) {
    if (!model.triangleMappings || !model.mappings) return;
    const int count = model.mappings.length();
    struct Box {
        int min[3] = {INT_MAX, INT_MAX, INT_MAX};
        int max[3] = {-INT_MAX, -INT_MAX, -INT_MAX};
    };
    std::vector<Box> boxes(count);
    for (const int triangle : triangles) {
        const int8_t mapping = model.triangleMappings.at(triangle);
        if (mapping == -1) continue;
        Box& box = boxes[mapping & 0xFF];
        for (const int vertex : {model.triangleA.at(triangle), model.triangleB.at(triangle), model.triangleC.at(triangle)}) {
            const int at[3] = {model.vertexX.at(vertex), model.vertexY.at(vertex), model.vertexZ.at(vertex)};
            for (int axis = 0; axis < 3; axis++) {
                box.min[axis] = std::min(box.min[axis], at[axis]);
                box.max[axis] = std::max(box.max[axis], at[axis]);
            }
        }
    }
    shapes_.resize(count);
    for (int i = 0; i < count; i++) {
        if (model.mappings[i].type <= TextureMapping::FLAT) continue;
        shapes_[i].x = (boxes[i].min[0] + boxes[i].max[0]) / 2;
        shapes_[i].y = (boxes[i].min[1] + boxes[i].max[1]) / 2;
        shapes_[i].z = (boxes[i].min[2] + boxes[i].max[2]) / 2;
        setMatrix(shapes_[i].matrix, model.mappings[i]);
    }
}

TextureCoordinates::Place TextureCoordinates::multiply(const float* m, int x, int y, int z) {
    return {(float)x * m[0] + (float)y * m[1] + (float)z * m[2], (float)x * m[3] + (float)y * m[4] + (float)z * m[5], (float)x * m[6] + (float)y * m[7] + (float)z * m[8]};
}

// From p, u goes to m and v to n.
TextureCoordinates::Corners TextureCoordinates::onPlane(const TextureMapping& mapping, const int (&vertices)[3]) const {
    const auto vertex = [this](int i) -> Vector { return {(float)model_.vertexX.at(i), (float)model_.vertexY.at(i), (float)model_.vertexZ.at(i)}; };
    const auto from = [](const Vector& a, const Vector& b) -> Vector { return {b.x - a.x, b.y - a.y, b.z - a.z}; };
    const Vector p = vertex(mapping.p);
    const Vector toM = from(p, vertex(mapping.m));
    const Vector toN = from(p, vertex(mapping.n));
    const Vector up = cross(toM, toN);
    const Vector alongU = cross(toN, up);
    const Vector alongV = cross(toM, up);
    const float scaleU = 1.0f / dot(alongU, toM);
    const float scaleV = 1.0f / dot(alongV, toN);
    Corners corners;
    for (int i = 0; i < 3; i++) {
        const Vector to = from(p, vertex(vertices[i]));
        corners.u[i] = dot(alongU, to) * scaleU;
        corners.v[i] = dot(alongV, to) * scaleV;
    }
    return corners;
}

TextureCoordinates::Corners TextureCoordinates::of(int triangle) const {
    Corners corners;
    const int8_t number = model_.triangleMappings ? model_.triangleMappings.at(triangle) : (int8_t)-1;
    if (number == -1) {
        corners.v[0] = corners.u[1] = corners.v[1] = 1.0f;
        corners.moved[1] = 1;
        corners.moved[2] = 2;
        return corners;
    }
    const TextureMapping& mapping = model_.mappings[number & 0xFF];
    const int vertices[3] = {model_.triangleA.at(triangle), model_.triangleB.at(triangle), model_.triangleC.at(triangle)};
    if (mapping.type == TextureMapping::FLAT) return onPlane(mapping, vertices);
    if (mapping.type < TextureMapping::CYLINDER || mapping.type > TextureMapping::SPHERE) return corners;

    const Shape& shape = shapes_[number & 0xFF];
    const float shift = (float)mapping.shift / 256.0f;
    const float shiftU = (float)mapping.shiftU / 256.0f, shiftV = (float)mapping.shiftV / 256.0f;
    const float around = (float)(mapping.scaleZ & 0xFFFF) / 1024.0f;  // CYLINDER: pictures that go around it
    if (mapping.type == TextureMapping::CUBE) {
        const auto edge = [&](const Array<int>& at, int to) { return at[vertices[to]] - at[vertices[0]]; };
        const int abX = edge(model_.vertexX, 1), abY = edge(model_.vertexY, 1), abZ = edge(model_.vertexZ, 1);
        const int acX = edge(model_.vertexX, 2), acY = edge(model_.vertexY, 2), acZ = edge(model_.vertexZ, 2);
        const Place normal = multiply(shape.matrix, abY * acZ - acY * abZ, abZ * acX - acZ * abX, abX * acY - acX * abY);
        corners.side = sideOfCube(normal.x / unsignedPart(64.0f, mapping.scaleX), normal.y / unsignedPart(64.0f, mapping.scaleY), normal.z / unsignedPart(64.0f, mapping.scaleZ));
    }
    for (int i = 0; i < 3; i++) {
        const int vertex = vertices[i];
        const Place at = multiply(shape.matrix, model_.vertexX.at(vertex) - shape.x, model_.vertexY.at(vertex) - shape.y, model_.vertexZ.at(vertex) - shape.z);
        float& u = corners.u[i];
        float& v = corners.v[i];
        if (mapping.type == TextureMapping::CYLINDER) {
            u = (float)std::atan2((double)at.x, (double)at.z) / TWO_PI + 0.5f;
            if (around != 1.0f) u *= around;
            v = at.y + shift + 0.5f;
        } else if (mapping.type == TextureMapping::SPHERE) {
            const float distance = (float)std::sqrt((double)(at.x * at.x + at.y * at.y + at.z * at.z));
            u = (float)std::atan2((double)at.x, (double)at.z) / TWO_PI + 0.5f;
            v = (float)std::asin((double)(at.y / distance)) / PI + shift + 0.5f;
        } else if (corners.side == 0) {
            u = at.x + shift + 0.5f;
            v = shiftV + 0.5f - at.z;
        } else if (corners.side == 1) {
            u = at.x + shift + 0.5f;
            v = at.z + shiftV + 0.5f;
        } else {
            v = shiftU + 0.5f - at.y;
            if (corners.side == 2) u = shift + 0.5f - at.x;
            else if (corners.side == 3) u = at.x + shift + 0.5f;
            else if (corners.side == 4) u = at.z + shiftV + 0.5f;
            else u = shiftV + 0.5f - at.z;
        }
        turnPicture(mapping.direction, u, v);
    }
    if (mapping.type != TextureMapping::CUBE) {
        const float picture = mapping.type == TextureMapping::CYLINDER ? around : 1.0f;
        float (&across)[3] = (mapping.direction & 1) == 0 ? corners.u : corners.v;
        corners.moved[1] = moveAcrossSeam(across[1], across[0], picture);
        corners.moved[2] = moveAcrossSeam(across[2], across[0], picture);
    }
    return corners;
}

} // namespace rt4
