#include "graphics/Mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "core/Arithmetic.h"
#include "core/MathUtils.h"

namespace rt4 {

namespace {

// Turns the points (a, b) around (0, 0).
void turn(int* a, int* b, int count, int angle) {
    const int sin = MathUtils::sin.at(angle), cos = MathUtils::cos.at(angle);
    for (int i = 0; i < count; i++) {
        const int turned = (b[i] * sin + a[i] * cos) >> 16;
        b[i] = (b[i] * cos - a[i] * sin) >> 16;
        a[i] = turned;
    }
}

// The height of the ground at a point, which has to be on the map.
int heightAt(const HeightMap& heights, int x, int z) {
    const int tileX = x >> 7, tileZ = z >> 7;
    const int partX = x & 127, partZ = z & 127;
    const int south = (heights.at(tileX, tileZ) * (128 - partX) + heights.at(tileX + 1, tileZ) * partX) >> 7;
    const int north = (heights.at(tileX, tileZ + 1) * (128 - partX) + heights.at(tileX + 1, tileZ + 1) * partX) >> 7;
    return (south * (128 - partZ) + north * partZ) >> 7;
}

int heightOrZero(const HeightMap& heights, int x, int z) {
    const int tileX = x >> 7, tileZ = z >> 7;
    if (tileX < 0 || tileZ < 0 || tileX + 1 >= heights.width() || tileZ + 1 >= heights.length()) return 0;
    return heightAt(heights, x, z);
}

int slopeAngle(int rise, int length) { return truncToInt(std::atan2((double)rise, (double)length) * 325.95) & 2047; }

} // namespace

Mesh::Mesh(const Mesh& other)
    : Entity(other), vertexCount(other.vertexCount), triangleCount(other.triangleCount), vertexX(other.vertexX), vertexY(other.vertexY), vertexZ(other.vertexZ) {}

void Mesh::rotateX(int angle) {
    turn(vertexZ.data(), vertexY.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateY(int angle) {
    turn(vertexX.data(), vertexZ.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateZ(int angle) {
    turn(vertexX.data(), vertexY.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateClockwise() {
    int* const xs = vertexX.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        const int x = xs[i];
        xs[i] = -zs[i];
        zs[i] = x;
    }
    verticesChanged();
}

void Mesh::rotateCounterClockwise() {
    int* const xs = vertexX.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        const int x = xs[i];
        xs[i] = zs[i];
        zs[i] = -x;
    }
    verticesChanged();
}

void Mesh::rotate180() {
    int* const xs = vertexX.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        xs[i] = -xs[i];
        zs[i] = -zs[i];
    }
    verticesChanged();
}

void Mesh::translate(int x, int y, int z) {
    int* const xs = vertexX.data();
    int* const ys = vertexY.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        xs[i] += x;
        ys[i] += y;
        zs[i] += z;
    }
    verticesChanged();
}

void Mesh::resize(int scaleX, int scaleY, int scaleZ) {
    int* const xs = vertexX.data();
    int* const ys = vertexY.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        xs[i] = xs[i] * scaleX / 128;
        ys[i] = ys[i] * scaleY / 128;
        zs[i] = zs[i] * scaleZ / 128;
    }
    verticesChanged();
}

const Bounds& Mesh::bounds() {
    Bounds& bounds = *bounds_;
    if (bounds.valid) return bounds;
    const int* const xs = vertexX.data();
    const int* const ys = vertexY.data();
    const int* const zs = vertexZ.data();
    int minX = 32767, minY = 32767, minZ = 32767;
    int maxX = -32768, maxY = -32768, maxZ = -32768;
    int radius = 0, reach = 0;  // squared
    for (int i = 0; i < vertexCount; i++) {
        const int x = xs[i], y = ys[i], z = zs[i];
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        minY = std::min(minY, y);
        maxY = std::max(maxY, y);
        minZ = std::min(minZ, z);
        maxZ = std::max(maxZ, z);
        const Wrapping distance = Wrapping(x) * x + Wrapping(z) * z;
        radius = std::max(radius, (int)distance);
        reach = std::max(reach, (int)(distance + Wrapping(y) * y));
    }
    bounds.minX = (int16_t)minX;
    bounds.maxX = (int16_t)maxX;
    bounds.minY = (int16_t)minY;
    bounds.maxY = (int16_t)maxY;
    bounds.minZ = (int16_t)minZ;
    bounds.maxZ = (int16_t)maxZ;
    bounds.radius = (int16_t)truncToInt(std::sqrt((double)radius) + 0.99);
    bounds.reach = (int16_t)truncToInt(std::sqrt((double)reach) + 0.99);
    bounds.valid = true;
    return bounds;
}

void Mesh::tiltToTerrain(const HeightMap& heights, int x, int y, int z, int sizeX, int sizeZ) {
    const int halfX = sizeX / 2, halfZ = sizeZ / 2;
    const int southWest = heightOrZero(heights, x - halfX, z - halfZ);
    const int southEast = heightOrZero(heights, x + halfX, z - halfZ);
    const int northWest = heightOrZero(heights, x - halfX, z + halfZ);
    const int northEast = heightOrZero(heights, x + halfX, z + halfZ);
    if (sizeZ != 0) {
        const int angle = slopeAngle(std::min(southWest, southEast) - std::min(northWest, northEast), sizeZ);
        if (angle != 0) rotateX(angle);
    }
    if (sizeX != 0) {
        const int angle = slopeAngle(std::min(southWest, northWest) - std::min(southEast, northEast), sizeX);
        if (angle != 0) rotateZ(angle);
    }
    const int rise = (std::min(southWest + northEast, southEast + northWest) >> 1) - y;
    if (rise != 0) translate(0, rise, 0);
}

bool Mesh::isOnSlope(int skew, const Bounds& bounds, const HeightMap& heights, const HeightMap* above, int x, int y, int z) {
    if (bounds.minX > bounds.maxX) return false;  // it has no vertices
    const int minX = x + bounds.minX, maxX = x + bounds.maxX;
    const int minZ = z + bounds.minZ, maxZ = z + bounds.maxZ;
    const auto isOn = [&](const HeightMap& map) {
        return minX >= 0 && (maxX + 128) >> 7 < map.width() && minZ >= 0 && (maxZ + 128) >> 7 < map.length();
    };
    if (skew != hillskew::HANG && !isOn(heights)) return false;
    if (skew == hillskew::HANG || skew == hillskew::STRETCH) return above != nullptr && isOn(*above);
    const int west = minX >> 7, east = (maxX + 127) >> 7;
    const int south = minZ >> 7, north = (maxZ + 127) >> 7;
    return heights.at(west, south) != y || heights.at(east, south) != y || heights.at(west, north) != y || heights.at(east, north) != y;
}

void Mesh::skewToTerrain(int skew, int amount, const Bounds& bounds, const Array<int>& fromY, const HeightMap& heights, const HeightMap* above, int x, int y, int z) {
    const int height = bounds.maxY - bounds.minY;
    const int top = bounds.minY;
    for (int i = 0; i < vertexCount; i++) {
        const int atX = vertexX[i] + x, atZ = vertexZ[i] + z;
        int& vertex = vertexY[i];
        vertex = fromY[i];
        if (skew == hillskew::FOLLOW) {
            vertex += heightAt(heights, atX, atZ) - y;
        } else if (skew == hillskew::FOLLOW_AT_FOOT) {
            const int partUp = divide(vertex << 16, top);
            if (partUp < amount) vertex += divide((heightAt(heights, atX, atZ) - y) * (amount - partUp), amount);
        } else if (skew == hillskew::HANG) {
            vertex += heightAt(*above, atX, atZ) + height - y;
        } else if (skew == hillskew::STRETCH) {
            const int ground = heightAt(heights, atX, atZ);
            const int room = ground - heightAt(*above, atX, atZ);
            vertex = ((divide(vertex << 8, height) * room) >> 8) - (y - ground);
        }
    }
    verticesChanged();
}

} // namespace rt4
