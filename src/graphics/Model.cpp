#include "graphics/Model.h"

#include <algorithm>

#include "core/Arithmetic.h"
#include "core/IntUtils.h"
#include "core/MathUtils.h"
#include "graphics/AnimBase.h"
#include "graphics/AnimFrame.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Rasteriser.h"
#include "world/ParticleSystem.h"

namespace rt4 {

bool Model::pickEnabled = false;
int Model::pickX = 0;
int Model::pickY = 0;
std::vector<int64_t> Model::picked;
int Model::originX_ = 0;
int Model::originY_ = 0;
int Model::originZ_ = 0;
bool Model::originIsNew_ = false;

namespace {

// Kinds of transformation in an AnimBase
enum : int { ORIGIN = 0, MOVE = 1, ROTATE = 2, SCALE = 3, ALPHA = 5, COLOR = 7 };

enum : int { SUBPIXEL_BITS = 4 };  // of a GlModel that is being animated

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

// The angle from a to b the short way around a circle of this size.
int shortWay(int a, int b, int circle) {
    const int difference = (b - a) & (circle - 1);
    return difference >= circle / 2 ? difference - circle : difference;
}

} // namespace

struct Model::Frames {
    const AnimBase* base;
    const AnimFrame* first;
    const AnimFrame* second;  // or null
    int time, duration;

    Frames(const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, const AnimBase* sharedBase = nullptr)
        : first(frameset1->frames[frame1].get()), second(frameset2 ? frameset2->frames[frame2].get() : nullptr), time(time), duration(duration) {
        base = sharedBase ? sharedBase : first->base.get();
        if (second && second->base.get() != base) second = nullptr;
    }
};

void Model::applyAnimation(const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, bool turnNormals) {
    applyMaskedAnimation(frameset1, frame1, frameset2, frame2, time, duration, ALL_PARTS, turnNormals, nullptr);
}

void Model::applyMaskedAnimation(const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, int partMask, bool turnNormals, const Array<int>& matrix) {
    if (frame1 == -1 || !startAnimation()) return;
    applyFrames(Frames(frameset1, frame1, frameset2, frame2, time, duration), nullptr, false, turnNormals, partMask, matrix);
    finishAnimation();
}

void Model::applyDualAnimation(const Ref<AnimFrameset>& framesetA1, int frameA1, const Ref<AnimFrameset>& framesetA2, int frameA2, int timeA, int durationA,
                               const Ref<AnimFrameset>& framesetB1, int frameB1, const Ref<AnimFrameset>& framesetB2, int frameB2, int timeB, int durationB,
                               const Array<bool>& second, bool turnNormals) {
    if (frameA1 == -1) return;
    if (second == nullptr || frameB1 == -1) {
        applyAnimation(framesetA1, frameA1, framesetA2, frameA2, timeA, durationA, turnNormals);
        return;
    }
    if (!startAnimation()) return;
    const Frames framesA(framesetA1, frameA1, framesetA2, frameA2, timeA, durationA);
    const Frames framesB(framesetB1, frameB1, framesetB2, frameB2, timeB, durationB, framesA.base);
    applyFrames(framesA, second, false, turnNormals, ALL_PARTS, nullptr);
    originX_ = originY_ = originZ_ = 0;
    applyFrames(framesB, second, true, turnNormals, ALL_PARTS, nullptr);
    finishAnimation();
}

void Model::applyShadowAnimation(const Ref<AnimFrameset>& frameset, int frameIndex) {
    if (frameIndex == -1 || !startAnimation()) return;
    const AnimFrame& frame = *frameset->frames[frameIndex];
    const AnimBase& base = *frame.base;
    for (int i = 0; i < frame.length; i++) {
        const int index = frame.indices[i];
        if (!base.shadow[index]) continue;
        if (frame.prevOriginIndices[i] != -1) transformAll(ORIGIN, 0, 0, 0);
        transformAll(base.types[index], frame.x[i], frame.y[i], frame.z[i]);
    }
    finishAnimation();
}

// The filter, if there is one, leaves out the transformations for which it doesn't have filterValue.
void Model::applyFrames(const Frames& frames, const Array<bool>& filter, bool filterValue, bool turnNormals, int partMask, const Array<int>& matrix) {
    const AnimBase& base = *frames.base;
    const auto isWanted = [&](int index) { return filter == nullptr || filter[index] == filterValue || base.types[index] == ORIGIN; };
    const auto apply = [&](int type, int index, int x, int y, int z) {
        transform(type, base.bones[index], x, y, z, turnNormals, partMask & base.parts[index], matrix);
    };
    const AnimFrame& first = *frames.first;
    if (!frames.second || frames.time == 0) {
        for (int i = 0; i < first.length; i++) {
            const int index = first.indices[i];
            if (!isWanted(index)) continue;
            if (first.prevOriginIndices[i] != -1) apply(ORIGIN, first.prevOriginIndices[i], 0, 0, 0);
            apply(base.types[index], index, first.x[i], first.y[i], first.z[i]);
        }
        return;
    }
    const AnimFrame& second = *frames.second;
    const int time = frames.time, duration = frames.duration;
    int nextFirst = 0, nextSecond = 0;
    for (int index = 0; index < base.transforms; index++) {
        const int inFirst = nextFirst < first.length && first.indices[nextFirst] == index ? nextFirst++ : -1;
        const int inSecond = nextSecond < second.length && second.indices[nextSecond] == index ? nextSecond++ : -1;
        if ((inFirst == -1 && inSecond == -1) || !isWanted(index)) continue;
        struct Step {
            int x, y, z;
            int origin;
            int flags;
        };
        const int type = base.types[index];
        const auto stepOf = [type](const AnimFrame& frame, int i) -> Step {
            const int none = type == SCALE ? 128 : 0;
            if (i == -1) return {none, none, none, -1, 0};
            return {frame.x[i], frame.y[i], frame.z[i], frame.prevOriginIndices[i], frame.flags[i]};
        };
        const Step a = stepOf(first, inFirst), b = stepOf(second, inSecond);
        const auto partWay = [&](int difference) { return divide(difference * time, duration); };
        int x = a.x, y = a.y, z = a.z;
        if ((a.flags & 2) != 0 || (b.flags & 1) != 0) {
            // stays until the next frame
        } else if (type == ROTATE) {
            x = (x + partWay(shortWay(a.x, b.x, 2048))) & 2047;
            y = (y + partWay(shortWay(a.y, b.y, 2048))) & 2047;
            z = (z + partWay(shortWay(a.z, b.z, 2048))) & 2047;
        } else {
            x = type == COLOR ? (x + partWay(shortWay(a.x, b.x, 64))) & 63 : x + partWay(b.x - a.x);  // hues are on a circle
            y += partWay(b.y - a.y);
            z += partWay(b.z - a.z);
        }
        const int origin = a.origin != -1 ? a.origin : b.origin;
        if (origin != -1) apply(ORIGIN, origin, 0, 0, 0);
        apply(type, index, x, y, z);
    }
}

void Model::turnQuarters(int clockwise, bool) {
    if (clockwise == 1) rotateClockwise();
    else if (clockwise == 2) rotate180();
    else if (clockwise == 3) rotateCounterClockwise();
}

bool Model::startAnimation() {
    if (boneVertices == nullptr) return false;
    if (gl_) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] <<= SUBPIXEL_BITS;
            vertexY[i] <<= SUBPIXEL_BITS;
            vertexZ[i] <<= SUBPIXEL_BITS;
        }
    }
    originX_ = originY_ = originZ_ = 0;
    return true;
}

void Model::finishAnimation() {
    if (gl_) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] = (vertexX[i] + 7) >> SUBPIXEL_BITS;
            vertexY[i] = (vertexY[i] + 7) >> SUBPIXEL_BITS;
            vertexZ[i] = (vertexZ[i] + 7) >> SUBPIXEL_BITS;
        }
    }
    verticesChanged();
}

// True if these bones have any triangles, in the mask or not.
template <typename Function>
bool Model::forTriangles(const Array<int>& bones, int mask, Function function) const {
    const int16_t* const sources = mask == ALL_PARTS ? nullptr : triangleSources.data();
    bool any = false;
    for (const int bone : bones) {
        if (bone >= boneTriangles.length()) continue;
        for (const int triangle : boneTriangles[bone]) {
            any = true;
            if (!sources || (mask & sources[triangle]) != 0) function(triangle);
        }
    }
    return any;
}

Model::Rotation::Rotation(int angleX, int angleY, int angleZ)
    : hasX_(angleX != 0), hasY_(angleY != 0), hasZ_(angleZ != 0),
      sinX_(MathUtils::sin[angleX]), cosX_(MathUtils::cos[angleX]),
      sinY_(MathUtils::sin[angleY]), cosY_(MathUtils::cos[angleY]),
      sinZ_(MathUtils::sin[angleZ]), cosZ_(MathUtils::cos[angleZ]) {}

void Model::transform(int type, const Array<int>& bones, int x, int y, int z, bool turnNormals, int mask, const Array<int>& allMatrix) {
    const int* const matrix = mask == ALL_PARTS ? nullptr : allMatrix.data();
    const int bits = gl_ ? SUBPIXEL_BITS : 0;
    int* const xs = vertexX.data();
    int* const ys = vertexY.data();
    int* const zs = vertexZ.data();
    if (type == ORIGIN) {
        int count = 0;
        int sumX = 0, sumY = 0, sumZ = 0;
        forVertices(bones, mask, [&](int i) {
            sumX += xs[i];
            sumY += ys[i];
            sumZ += zs[i];
            count++;
        });
        originX_ = x << bits;
        originY_ = y << bits;
        originZ_ = z << bits;
        if (count == 0) return;
        originX_ += sumX / count;
        originY_ += sumY / count;
        originZ_ += sumZ / count;
        if (mask != ALL_PARTS) originIsNew_ = true;
    } else if (type == MOVE) {
        Point by = {x, y, z};
        if (matrix) by = multiply(matrix, by);
        by = {by.x << bits, by.y << bits, by.z << bits};
        forVertices(bones, mask, [&](int i) {
            xs[i] += by.x;
            ys[i] += by.y;
            zs[i] += by.z;
        });
    } else if (type == ROTATE || type == SCALE) {
        const int originX = originX_, originY = originY_, originZ = originZ_;
        if (matrix) {
            transformByMatrix(type, bones, x, y, z, mask, matrix);
        } else if (type == ROTATE) {
            const Rotation rotation(x, y, z);
            forVertices(bones, mask, [&](int i) {
                int atX = xs[i] - originX, atY = ys[i] - originY, atZ = zs[i] - originZ;
                rotation.apply(atX, atY, atZ);
                xs[i] = atX + originX;
                ys[i] = atY + originY;
                zs[i] = atZ + originZ;
            });
            if (turnNormals) this->turnNormals(bones, mask, rotation);
        } else if (gl_) {
            forVertices(bones, mask, [&](int i) {
                xs[i] = ((xs[i] - originX) * x >> 7) + originX;
                ys[i] = ((ys[i] - originY) * y >> 7) + originY;
                zs[i] = ((zs[i] - originZ) * z >> 7) + originZ;
            });
        } else {
            forVertices(bones, mask, [&](int i) {
                xs[i] = (xs[i] - originX) * x / 128 + originX;
                ys[i] = (ys[i] - originY) * y / 128 + originY;
                zs[i] = (zs[i] - originZ) * z / 128 + originZ;
            });
        }
    } else if (type == ALPHA) {
        if (boneTriangles == nullptr || triangleAlpha == nullptr) return;
        if (forTriangles(bones, mask, [&](int i) { addAlpha(i, x); })) alphaChanged();
    } else if (type == COLOR) {
        if (boneTriangles == nullptr) return;
        if (forTriangles(bones, mask, [&](int i) { addColor(i, x, y, z); })) colorsChanged();
    }
}

// Turns or scales a part that was put on the model with a matrix, as if it hadn't been: it is taken off
// with the matrix the other way around, transformed, and put back on. In the matrix are nine numbers
// that turn it, three to add after that, and three to add after turning it back.
void Model::transformByMatrix(int type, const Array<int>& bones, int x, int y, int z, int mask, const int* matrix) {
    const int bits = gl_ ? SUBPIXEL_BITS : 0;
    const Point on = {matrix[9] << bits, matrix[10] << bits, matrix[11] << bits};
    const Point off = {matrix[12] << bits, matrix[13] << bits, matrix[14] << bits};
    Point origin = {originX_, originY_, originZ_};
    if (originIsNew_) {
        origin = add(multiplyTransposed(matrix, origin), off);
        originX_ = origin.x;
        originY_ = origin.y;
        originZ_ = origin.z;
        originIsNew_ = false;
    }
    int change[9] = {};
    if (type == ROTATE) {
        const int sinX = MathUtils::sin[x] >> 1, cosX = MathUtils::cos[x] >> 1;
        const int sinY = MathUtils::sin[y] >> 1, cosY = MathUtils::cos[y] >> 1;
        const int sinZ = MathUtils::sin[z] >> 1, cosZ = MathUtils::cos[z] >> 1;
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
    const Point pivot = add(multiply(change, {-origin.x, -origin.y, -origin.z}), origin);
    const Point step = add(multiply(matrix, add(multiply(change, off), pivot)), on);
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
    forVertices(bones, mask, [&](int i) {
        const Point moved = add(multiply(all, {vertexX[i], vertexY[i], vertexZ[i]}), step);
        vertexX[i] = moved.x;
        vertexY[i] = moved.y;
        vertexZ[i] = moved.z;
    });
}

// The same for the whole model.
void Model::transformAll(int type, int x, int y, int z) {
    if (type == ORIGIN) {
        originX_ = x;
        originY_ = y;
        originZ_ = z;
        if (vertexCount == 0) return;
        int sumX = 0, sumY = 0, sumZ = 0;
        for (int i = 0; i < vertexCount; i++) {
            sumX += vertexX[i];
            sumY += vertexY[i];
            sumZ += vertexZ[i];
        }
        originX_ += sumX / vertexCount;
        originY_ += sumY / vertexCount;
        originZ_ += sumZ / vertexCount;
    } else if (type == MOVE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] += x;
            vertexY[i] += y;
            vertexZ[i] += z;
        }
    } else if (type == ROTATE) {
        const Rotation rotation(x, y, z);
        for (int i = 0; i < vertexCount; i++) {
            int atX = vertexX[i] - originX_, atY = vertexY[i] - originY_, atZ = vertexZ[i] - originZ_;
            rotation.apply(atX, atY, atZ);
            vertexX[i] = atX + originX_;
            vertexY[i] = atY + originY_;
            vertexZ[i] = atZ + originZ_;
        }
    } else if (type == SCALE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] = (vertexX[i] - originX_) * x / 128 + originX_;
            vertexY[i] = (vertexY[i] - originY_) * y / 128 + originY_;
            vertexZ[i] = (vertexZ[i] - originZ_) * z / 128 + originZ_;
        }
    } else if (type == ALPHA) {
        if (triangleAlpha == nullptr) return;
        for (int i = 0; i < triangleCount; i++) addAlpha(i, x);
        alphaChanged();
    } else if (type == COLOR) {
        for (int i = 0; i < triangleCount; i++) addColor(i, x, y, z);
        colorsChanged();
    }
}

void Model::addAlpha(int triangle, int amount) {
    int8_t& alpha = triangleAlpha[triangle];
    alpha = (int8_t)ints::clamp((alpha & 0xFF) + amount * 8, 0, 255);
}

void Model::addColor(int triangle, int hue, int saturation, int lightness) {
    int16_t& color = triangleColors[triangle];
    if (gl_) saturation /= 4;
    const int newHue = ((color >> 10) + hue) & 63;
    const int newSaturation = ints::clamp(((color >> 7) & 7) + saturation, 0, 7);
    const int newLightness = ints::clamp((color & 127) + lightness, 0, 127);
    color = (int16_t)(newHue << 10 | newSaturation << 7 | newLightness);
}

Array<Array<int>> Model::groupByBone(const Array<int>& bones, int count) {
    int sizes[256] = {};
    int last = 0;
    for (int i = 0; i < count; i++) {
        const int bone = bones[i] & 0xFF;
        sizes[bone]++;
        last = std::max(last, bone);
    }
    Array<Array<int>> groups(last + 1);
    for (int bone = 0; bone <= last; bone++) {
        groups[bone] = Array<int>(sizes[bone]);
        sizes[bone] = 0;
    }
    for (int i = 0; i < count; i++) {
        const int bone = bones[i] & 0xFF;
        groups[bone][sizes[bone]++] = i;
    }
    return groups;
}

bool Model::isVisible(View& view, bool& mayPick, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int maxDepth, bool wantsPick) {
    const Bounds& box = bounds();
    mayPick = false;
    const int radius = box.radius;
    const int ahead = (z * cameraYawCos - x * cameraYawSin) >> 16;
    view.depth = (y * pitchSin + ahead * pitchCos) >> 16;
    view.farthest = view.depth + ((radius * pitchCos + box.maxY * pitchSin) >> 16);
    if (view.farthest <= 50) return false;
    view.nearest = view.depth + ((-radius * pitchCos + box.minY * pitchSin) >> 16);
    if (view.nearest >= maxDepth) return false;
    const int middleX = (z * cameraYawSin + x * cameraYawCos) >> 16;
    const int left = (middleX - radius) << 9, right = (middleX + radius) << 9;
    if (right / view.farthest <= Rasteriser::screenLowerX || left / view.farthest >= Rasteriser::screenUpperX) return false;
    const int middleY = (y * pitchCos - ahead * pitchSin) >> 16;
    const int bottom = (middleY + ((radius * pitchSin + box.maxY * pitchCos) >> 16)) << 9;
    if (bottom / view.farthest <= Rasteriser::screenLowerY) return false;
    const int top = (middleY + ((-radius * pitchSin + box.minY * pitchCos) >> 16)) << 9;
    if (top / view.farthest >= Rasteriser::screenUpperY) return false;

    view.isTurned = yaw != 0;
    view.yawSin = MathUtils::sin[yaw];
    view.yawCos = MathUtils::cos[yaw];
    view.pitchSin = pitchSin;
    view.pitchCos = pitchCos;
    view.cameraYawSin = cameraYawSin;
    view.cameraYawCos = cameraYawCos;
    view.x = x;
    view.y = y;
    view.z = z;

    if (!wantsPick || !pickEnabled || view.nearest <= 0) return true;
    int minX = left / (middleX > 0 ? view.farthest : view.nearest);
    int maxX = right / (middleX > 0 ? view.nearest : view.farthest);
    int minY = top / (middleY > 0 ? view.farthest : view.nearest);
    int maxY = bottom / (middleY > 0 ? view.nearest : view.farthest);
    const auto isInside = [&] { return pickX >= minX && pickX <= maxX && pickY >= minY && pickY <= maxY; };
    if (!isInside()) return true;
    // That was a guess; now the box itself
    minX = minY = 999999;
    maxX = maxY = -999999;
    for (int corner = 0; corner < 8; corner++) {
        int cornerX = corner & 1 ? box.maxX : box.minX;
        int cornerZ = corner & 2 ? box.maxZ : box.minZ;
        int cornerY = corner & 4 ? box.maxY : box.minY;
        view.apply(cornerX, cornerY, cornerZ);
        if (cornerZ <= 0) continue;
        const int screenX = (cornerX << 9) / cornerZ, screenY = (cornerY << 9) / cornerZ;
        minX = std::min(minX, screenX);
        maxX = std::max(maxX, screenX);
        minY = std::min(minY, screenY);
        maxY = std::max(maxY, screenY);
    }
    mayPick = isInside();
    return true;
}

// Whether the point is in the box around the triangle.
bool Model::isNearTriangle(int x, int y, int xA, int yA, int xB, int yB, int xC, int yC) {
    return !(y < yA && y < yB && y < yC) && !(y > yA && y > yB && y > yC) && !(x < xA && x < xB && x < xC) && !(x > xA && x > xB && x > xC);
}

} // namespace rt4
