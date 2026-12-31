#include "graphics/Posing.h"

#include "core/Arithmetic.h"
#include "core/MathUtils.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

using namespace transformation;

namespace posing {

namespace {

int divide15(int value) { return (value + 16384) >> 15; }

struct Point {
    int x, y, z;
};

// Three rows of three, times 32768, and what comes out times that again.
Point multiply(const int* m, const Point& p) {
    return {divide15(m[0] * p.x + m[1] * p.y + m[2] * p.z), divide15(m[3] * p.x + m[4] * p.y + m[5] * p.z), divide15(m[6] * p.x + m[7] * p.y + m[8] * p.z)};
}
Point multiplyTransposed(const int* m, const Point& p) {
    return {divide15(m[0] * p.x + m[3] * p.y + m[6] * p.z), divide15(m[1] * p.x + m[4] * p.y + m[7] * p.z), divide15(m[2] * p.x + m[5] * p.y + m[8] * p.z)};
}
Point add(const Point& a, const Point& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }

} // namespace

Rotation::Rotation(int angleX, int angleY, int angleZ)
    : hasX_(angleX != 0), hasY_(angleY != 0), hasZ_(angleZ != 0),
      sinX_(MathUtils::sin.at(angleX)), cosX_(MathUtils::cos.at(angleX)),
      sinY_(MathUtils::sin.at(angleY)), cosY_(MathUtils::cos.at(angleY)),
      sinZ_(MathUtils::sin.at(angleZ)), cosZ_(MathUtils::cos.at(angleZ)) {}

namespace {

// Turns or scales a part that was put on the model with a matrix, as if it hadn't been: it is taken off
// with the matrix the other way around, transformed, and put back on. In the matrix are nine numbers
// that turn it, three to add after that, and three to add after turning it back.
void transformByMatrix(const Body& body, ModelPivot& pivot, int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix, int bits) {
    const Point on = {matrix[9] << bits, matrix[10] << bits, matrix[11] << bits};
    const Point off = {matrix[12] << bits, matrix[13] << bits, matrix[14] << bits};
    Point origin = {pivot.x, pivot.y, pivot.z};
    if (pivot.isNew) {
        origin = add(multiplyTransposed(matrix, origin), off);
        pivot.x = origin.x;
        pivot.y = origin.y;
        pivot.z = origin.z;
        pivot.isNew = false;
    }
    int change[9] = {};
    if (type == ROTATE) {
        const int sinX = MathUtils::sin.at(x) >> 1, cosX = MathUtils::cos.at(x) >> 1;
        const int sinY = MathUtils::sin.at(y) >> 1, cosY = MathUtils::cos.at(y) >> 1;
        const int sinZ = MathUtils::sin.at(z) >> 1, cosZ = MathUtils::cos.at(z) >> 1;
        const int sinXcosZ = divide15(sinX * cosZ), sinXsinZ = divide15(sinX * sinZ);
        change[0] = divide15(cosY * cosZ + sinY * sinXsinZ);
        change[1] = divide15(-cosY * sinZ + sinY * sinXcosZ);
        change[2] = divide15(sinY * cosX);
        change[3] = divide15(cosX * sinZ);
        change[4] = divide15(cosX * cosZ);
        change[5] = -sinX;
        change[6] = divide15(-sinY * cosZ + cosY * sinXsinZ);
        change[7] = divide15(sinY * sinZ + cosY * sinXcosZ);
        change[8] = divide15(cosY * cosX);
    } else {
        change[0] = (x << 15) >> 7;
        change[4] = (y << 15) >> 7;
        change[8] = (z << 15) >> 7;
    }
    // All of it as one matrix, and one step to add
    const Point moved = add(multiply(change, {-origin.x, -origin.y, -origin.z}), origin);
    const Point step = add(multiply(matrix, add(multiply(change, off), moved)), on);
    int offAndChanged[9], all[9];
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            int sum = 0;
            for (int i = 0; i < 3; i++) sum += change[row * 3 + i] * matrix[column * 3 + i];
            offAndChanged[row * 3 + column] = divide15(sum);
        }
    }
    for (int row = 0; row < 3; row++) {
        for (int column = 0; column < 3; column++) {
            int sum = 0;
            for (int i = 0; i < 3; i++) sum += matrix[row * 3 + i] * offAndChanged[i * 3 + column];
            all[row * 3 + column] = divide15(sum);
        }
    }
    forVertices(body, bones, mask, [&](int i) {
        const Point put = add(multiply(all, {body.x[i], body.y[i], body.z[i]}), step);
        body.x[i] = put.x;
        body.y[i] = put.y;
        body.z[i] = put.z;
    });
}

} // namespace

void transform(const Body& body, ModelPivot& pivot, int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix, int bits) {
    int* const xs = body.x;
    int* const ys = body.y;
    int* const zs = body.z;
    if (type == ORIGIN) {
        int count = 0;
        int sumX = 0, sumY = 0, sumZ = 0;
        forVertices(body, bones, mask, [&](int i) {
            sumX += xs[i];
            sumY += ys[i];
            sumZ += zs[i];
            count++;
        });
        pivot.x = x << bits;
        pivot.y = y << bits;
        pivot.z = z << bits;
        if (count == 0) return;
        pivot.x += sumX / count;
        pivot.y += sumY / count;
        pivot.z += sumZ / count;
        if (mask != ALL_PARTS) pivot.isNew = true;
    } else if (type == MOVE) {
        Point by = {x, y, z};
        if (matrix) by = multiply(matrix, by);
        by = {by.x << bits, by.y << bits, by.z << bits};
        forVertices(body, bones, mask, [&](int i) {
            xs[i] += by.x;
            ys[i] += by.y;
            zs[i] += by.z;
        });
    } else if (type == ROTATE || type == SCALE) {
        const int originX = pivot.x, originY = pivot.y, originZ = pivot.z;
        if (matrix) {
            transformByMatrix(body, pivot, type, bones, x, y, z, mask, matrix, bits);
        } else if (type == ROTATE) {
            const Rotation rotation(x, y, z);
            forVertices(body, bones, mask, [&](int i) {
                int atX = xs[i] - originX, atY = ys[i] - originY, atZ = zs[i] - originZ;
                rotation.apply(atX, atY, atZ);
                xs[i] = atX + originX;
                ys[i] = atY + originY;
                zs[i] = atZ + originZ;
            });
        } else if (bits != 0) {
            forVertices(body, bones, mask, [&](int i) {
                xs[i] = (Wrapping(xs[i] - originX) * x >> 7) + originX;
                ys[i] = (Wrapping(ys[i] - originY) * y >> 7) + originY;
                zs[i] = (Wrapping(zs[i] - originZ) * z >> 7) + originZ;
            });
        } else {
            forVertices(body, bones, mask, [&](int i) {
                xs[i] = (int)(Wrapping(xs[i] - originX) * x) / 128 + originX;
                ys[i] = (int)(Wrapping(ys[i] - originY) * y) / 128 + originY;
                zs[i] = (int)(Wrapping(zs[i] - originZ) * z) / 128 + originZ;
            });
        }
    }
}

} // namespace posing

} // namespace rt4
