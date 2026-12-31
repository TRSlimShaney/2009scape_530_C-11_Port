#include "graphics/Model.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>

#include "config/GlobalConfig.h"
#include "core/Arithmetic.h"
#include "core/Array.h"
#include "core/IntUtils.h"
#include "core/MathUtils.h"
#include "graphics/AnimFrameset.h"
#include "graphics/AnimLoop.h"
#include "graphics/Rasteriser.h"
#include "graphics/ModelPicks.h"

namespace rt4 {


using namespace transformation;

namespace {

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
    Ref<AnimFrame> first;
    Ref<AnimFrame> second;  // or null
    int time, duration;

    Frames(const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, const AnimBase* sharedBase = nullptr)
        : first(frameset1->frame(frame1)), second(frameset2 ? frameset2->frame(frame2) : nullptr), time(time), duration(duration) {
        base = sharedBase ? sharedBase : first->base.get();
        if (second && second->base.get() != base) second = nullptr;
    }
};

void Model::applyAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, bool turnNormals) {
    applyMaskedAnimation(client, frameset1, frame1, frameset2, frame2, time, duration, ALL_PARTS, turnNormals, {});
}

void Model::applyMaskedAnimation(Client& client, const Ref<AnimFrameset>& frameset1, int frame1, const Ref<AnimFrameset>& frameset2, int frame2, int time, int duration, int partMask, bool turnNormals, ArrayView<const int> matrix) {
    if (frame1 == -1 || !startAnimation(client)) return;
    applyFrames(client, Frames(frameset1, frame1, frameset2, frame2, time, duration), {}, false, turnNormals, partMask, matrix);
    finishAnimation();
}

void Model::applyDualAnimation(Client& client, const Ref<AnimFrameset>& framesetA1, int frameA1, const Ref<AnimFrameset>& framesetA2, int frameA2, int timeA, int durationA,
                               const Ref<AnimFrameset>& framesetB1, int frameB1, const Ref<AnimFrameset>& framesetB2, int frameB2, int timeB, int durationB,
                               ArrayView<const bool> second, bool turnNormals) {
    if (frameA1 == -1) return;
    if (second.empty() || frameB1 == -1) {
        applyAnimation(client, framesetA1, frameA1, framesetA2, frameA2, timeA, durationA, turnNormals);
        return;
    }
    if (!startAnimation(client)) return;
    const Frames framesA(framesetA1, frameA1, framesetA2, frameA2, timeA, durationA);
    const Frames framesB(framesetB1, frameB1, framesetB2, frameB2, timeB, durationB, framesA.base);
    applyFrames(client, framesA, second, false, turnNormals, ALL_PARTS, {});
    client.pivot.x = client.pivot.y = client.pivot.z = 0;
    applyFrames(client, framesB, second, true, turnNormals, ALL_PARTS, {});
    finishAnimation();
}

void Model::applyShadowAnimation(Client& client, const Ref<AnimFrameset>& frameset, int frameIndex) {
    if (frameIndex == -1 || !startAnimation(client)) return;
    const Ref<AnimFrame> held = frameset->frame(frameIndex);
    const AnimFrame& frame = *held;
    const AnimBase& base = *frame.base;
    for (const AnimFrame::Move& move : frame.moves) {
        const AnimBase::Group& group = base.groups[move.group];
        if (!group.movesShadow) continue;
        if (move.origin != -1) transformAll(client, ORIGIN, 0, 0, 0);
        transformAll(client, group.type, move.x, move.y, move.z);
    }
    finishAnimation();
}

// The filter, if there is one, leaves out the transformations for which it doesn't have filterValue.
void Model::applyFrames(Client& client, const Frames& frames, ArrayView<const bool> filter, bool filterValue, bool turnNormals, int partMask, ArrayView<const int> matrix) {
    const AnimBase& base = *frames.base;
    const auto isWanted = [&](int index) { return filter.empty() || filter[index] == filterValue || base.groups[index].type == ORIGIN; };
    const auto apply = [&](int type, int index, int x, int y, int z) {
        const AnimBase::Group& group = base.groups[index];
        transform(client, type, group.bones, x, y, z, turnNormals, partMask & group.parts, matrix);
    };
    const AnimFrame& first = *frames.first;
    if (!frames.second || frames.time == 0) {
        for (const AnimFrame::Move& move : first.moves) {
            if (!isWanted(move.group)) continue;
            if (move.origin != -1) apply(ORIGIN, move.origin, 0, 0, 0);
            apply(base.groups[move.group].type, move.group, move.x, move.y, move.z);
        }
        return;
    }
    const AnimFrame& second = *frames.second;
    const int time = frames.time, duration = frames.duration;
    size_t nextFirst = 0, nextSecond = 0;
    for (int index = 0; index < base.groups.length(); index++) {
        const bool isInFirst = nextFirst < first.moves.size() && first.moves[nextFirst].group == index;
        const bool isInSecond = nextSecond < second.moves.size() && second.moves[nextSecond].group == index;
        const int type = base.groups[index].type;
        const int16_t none = type == SCALE ? 128 : 0;
        const AnimFrame::Move still = {(int16_t)index, none, none, none, -1, 0};
        const AnimFrame::Move& a = isInFirst ? first.moves[nextFirst++] : still;
        const AnimFrame::Move& b = isInSecond ? second.moves[nextSecond++] : still;
        if ((!isInFirst && !isInSecond) || !isWanted(index)) continue;
        const auto partWay = [&](int difference) { return divide(difference * time, duration); };
        int x = a.x, y = a.y, z = a.z;
        if ((a.flags & 2) != 0 || (b.flags & 1) != 0) {
            // stays until the next frame
        } else if (type == ROTATE) {
            int to[3] = {b.x, b.y, b.z};
            if (!client.config.keepsMistakes) takeNearerAngles({x, y, z}, to);
            x = (x + partWay(shortWay(x, to[0], 2048))) & 2047;
            y = (y + partWay(shortWay(y, to[1], 2048))) & 2047;
            z = (z + partWay(shortWay(z, to[2], 2048))) & 2047;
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

bool Model::startAnimation(Client& client) {
    if (boneVertices == nullptr) return false;
    if (gl_) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] <<= SUBPIXEL_BITS;
            vertexY[i] <<= SUBPIXEL_BITS;
            vertexZ[i] <<= SUBPIXEL_BITS;
        }
    }
    client.pivot.x = client.pivot.y = client.pivot.z = 0;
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
bool Model::forTriangles(ArrayView<const uint8_t> bones, int mask, Function function) const {
    const int16_t* const sources = mask == ALL_PARTS ? nullptr : triangleSources.data();
    bool any = false;
    for (const uint8_t bone : bones) {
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
      sinX_(MathUtils::sin.at(angleX)), cosX_(MathUtils::cos.at(angleX)),
      sinY_(MathUtils::sin.at(angleY)), cosY_(MathUtils::cos.at(angleY)),
      sinZ_(MathUtils::sin.at(angleZ)), cosZ_(MathUtils::cos.at(angleZ)) {}

void Model::transform(Client& client, int type, ArrayView<const uint8_t> bones, int x, int y, int z, bool turnNormals, int mask, ArrayView<const int> allMatrix) {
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
        client.pivot.x = x << bits;
        client.pivot.y = y << bits;
        client.pivot.z = z << bits;
        if (count == 0) return;
        client.pivot.x += sumX / count;
        client.pivot.y += sumY / count;
        client.pivot.z += sumZ / count;
        if (mask != ALL_PARTS) client.pivot.isNew = true;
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
        const int originX = client.pivot.x, originY = client.pivot.y, originZ = client.pivot.z;
        if (matrix) {
            transformByMatrix(client, type, bones, x, y, z, mask, matrix);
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
                xs[i] = (Wrapping(xs[i] - originX) * x >> 7) + originX;
                ys[i] = (Wrapping(ys[i] - originY) * y >> 7) + originY;
                zs[i] = (Wrapping(zs[i] - originZ) * z >> 7) + originZ;
            });
        } else {
            forVertices(bones, mask, [&](int i) {
                xs[i] = (int)(Wrapping(xs[i] - originX) * x) / 128 + originX;
                ys[i] = (int)(Wrapping(ys[i] - originY) * y) / 128 + originY;
                zs[i] = (int)(Wrapping(zs[i] - originZ) * z) / 128 + originZ;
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
void Model::transformByMatrix(Client& client, int type, ArrayView<const uint8_t> bones, int x, int y, int z, int mask, const int* matrix) {
    const int bits = gl_ ? SUBPIXEL_BITS : 0;
    const Point on = {matrix[9] << bits, matrix[10] << bits, matrix[11] << bits};
    const Point off = {matrix[12] << bits, matrix[13] << bits, matrix[14] << bits};
    Point origin = {client.pivot.x, client.pivot.y, client.pivot.z};
    if (client.pivot.isNew) {
        origin = add(multiplyTransposed(matrix, origin), off);
        client.pivot.x = origin.x;
        client.pivot.y = origin.y;
        client.pivot.z = origin.z;
        client.pivot.isNew = false;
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
void Model::transformAll(Client& client, int type, int x, int y, int z) {
    if (type == ORIGIN) {
        client.pivot.x = x;
        client.pivot.y = y;
        client.pivot.z = z;
        if (vertexCount == 0) return;
        int sumX = 0, sumY = 0, sumZ = 0;
        for (int i = 0; i < vertexCount; i++) {
            sumX += vertexX[i];
            sumY += vertexY[i];
            sumZ += vertexZ[i];
        }
        client.pivot.x += sumX / vertexCount;
        client.pivot.y += sumY / vertexCount;
        client.pivot.z += sumZ / vertexCount;
    } else if (type == MOVE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] += x;
            vertexY[i] += y;
            vertexZ[i] += z;
        }
    } else if (type == ROTATE) {
        const Rotation rotation(x, y, z);
        for (int i = 0; i < vertexCount; i++) {
            int atX = vertexX[i] - client.pivot.x, atY = vertexY[i] - client.pivot.y, atZ = vertexZ[i] - client.pivot.z;
            rotation.apply(atX, atY, atZ);
            vertexX[i] = atX + client.pivot.x;
            vertexY[i] = atY + client.pivot.y;
            vertexZ[i] = atZ + client.pivot.z;
        }
    } else if (type == SCALE) {
        for (int i = 0; i < vertexCount; i++) {
            vertexX[i] = (vertexX[i] - client.pivot.x) * x / 128 + client.pivot.x;
            vertexY[i] = (vertexY[i] - client.pivot.y) * y / 128 + client.pivot.y;
            vertexZ[i] = (vertexZ[i] - client.pivot.z) * z / 128 + client.pivot.z;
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

BoneGroups::BoneGroups(ArrayView<const int> bones, int count) {
    int next[256] = {};
    int last = 0;
    for (int i = 0; i < count; i++) {
        const int bone = bones[i] & 0xFF;
        next[bone]++;
        last = std::max(last, bone);
    }
    data_ = Array<uint16_t>(last + 3 + count);
    data_[0] = (uint16_t)(last + 1);
    int start = 0;
    for (int bone = 0; bone <= last; bone++) {
        const int size = next[bone];
        next[bone] = start;
        data_[1 + bone] = (uint16_t)start;
        start += size;
    }
    data_[last + 2] = (uint16_t)start;
    for (int i = 0; i < count; i++) data_[last + 3 + next[bones[i] & 0xFF]++] = (uint16_t)i;
}

bool Model::isVisible(Client& client, View& view, bool& mayPick, int yaw, int pitchSin, int pitchCos, int cameraYawSin, int cameraYawCos, int x, int y, int z, int maxDepth, bool wantsPick) {
    const Wrapping wideX = x, wideY = y, wideZ = z;
    const Bounds& box = bounds();
    mayPick = false;
    const int radius = box.radius;
    const Wrapping ahead = (wideZ * cameraYawCos - wideX * cameraYawSin) >> 16;
    view.depth = (wideY * pitchSin + ahead * pitchCos) >> 16;
    view.farthest = view.depth + ((Wrapping(radius) * pitchCos + Wrapping(box.maxY) * pitchSin) >> 16);
    if (view.farthest <= 50) return false;
    view.nearest = view.depth + ((Wrapping(-radius) * pitchCos + Wrapping(box.minY) * pitchSin) >> 16);
    if (view.nearest >= maxDepth) return false;
    const Wrapping middleX = (wideZ * cameraYawSin + wideX * cameraYawCos) >> 16;
    const auto onPicture = [&](int across) { return Wrapping(client.rasteriser.zoomed(across)) << 9; };
    const int left = onPicture(middleX - radius), right = onPicture(middleX + radius);
    const int margin = client.rasteriser.screenMargin;
    if (right / view.farthest <= client.rasteriser.screenLowerX - margin || left / view.farthest >= client.rasteriser.screenUpperX + margin) return false;
    const Wrapping middleY = (wideY * pitchCos - ahead * pitchSin) >> 16;
    const int bottom = onPicture(middleY + ((Wrapping(radius) * pitchSin + Wrapping(box.maxY) * pitchCos) >> 16));
    if (bottom / view.farthest <= client.rasteriser.screenLowerY - margin) return false;
    const int top = onPicture(middleY + ((Wrapping(-radius) * pitchSin + Wrapping(box.minY) * pitchCos) >> 16));
    if (top / view.farthest >= client.rasteriser.screenUpperY + margin) return false;

    view.zoom = client.rasteriser.zoom;
    view.isTurned = yaw != 0;
    view.yawSin = MathUtils::sin.at(yaw);
    view.yawCos = MathUtils::cos.at(yaw);
    view.pitchSin = pitchSin;
    view.pitchCos = pitchCos;
    view.cameraYawSin = cameraYawSin;
    view.cameraYawCos = cameraYawCos;
    view.x = x;
    view.y = y;
    view.z = z;

    if (!wantsPick || !client.picks.isEnabled || view.nearest <= 0) return true;
    int minX = left / (middleX > 0 ? view.farthest : view.nearest);
    int maxX = right / (middleX > 0 ? view.nearest : view.farthest);
    int minY = top / (middleY > 0 ? view.farthest : view.nearest);
    int maxY = bottom / (middleY > 0 ? view.nearest : view.farthest);
    const auto isInside = [&] { return client.picks.x >= minX && client.picks.x <= maxX && client.picks.y >= minY && client.picks.y <= maxY; };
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
