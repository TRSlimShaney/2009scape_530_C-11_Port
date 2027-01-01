#include "graphics/Mesh.h"
#include "graphics/VertexLoops.h"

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
    : Entity(other), vertexCount(other.vertexCount), triangleCount(other.triangleCount), vertexX(other.vertexX), vertexY(other.vertexY), vertexZ(other.vertexZ), packedToShow_(other.packedToShow_), isPackedToShow_(other.isPackedToShow_) {}

void Mesh::unpackToShow() const {
    isPackedToShow_ = false;
    vertexloops::unpack(packedToShow_.data(), vertexCount, vertexX.data(), vertexY.data(), vertexZ.data());
}

void Mesh::rotateX(int angle) {
    needVertices();
    turn(vertexZ.data(), vertexY.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateY(int angle) {
    needVertices();
    turn(vertexX.data(), vertexZ.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateZ(int angle) {
    needVertices();
    turn(vertexX.data(), vertexY.data(), vertexCount, angle);
    verticesChanged();
}

void Mesh::rotateClockwise() {
    needVertices();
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
    needVertices();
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
    needVertices();
    int* const xs = vertexX.data();
    int* const zs = vertexZ.data();
    for (int i = 0; i < vertexCount; i++) {
        xs[i] = -xs[i];
        zs[i] = -zs[i];
    }
    verticesChanged();
}

void Mesh::translate(int x, int y, int z) {
    needVertices();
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
    if (isPackedToShow_) {
        for (int i = 0; i < vertexCount; i++) {
            uint64_t& vertex = packedToShow_[i];
            const int x = (int16_t)vertex * scaleX / 128, y = (int16_t)(vertex >> 16) * scaleY / 128, z = (int16_t)(vertex >> 32) * scaleZ / 128;
            vertex = (uint64_t)(uint16_t)x | (uint64_t)(uint16_t)y << 16 | (uint64_t)(uint16_t)z << 32;
        }
        verticesChanged();
        return;
    }
    needVertices();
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

void Mesh::keep(Kept& to) {
    to.vertices.assign(packedToShow_.data(), packedToShow_.data() + vertexCount);
    to.bounds = bounds();
}

void Mesh::showAgain(const Kept& from) {
    std::copy(from.vertices.begin(), from.vertices.end(), packedToShow_.data());
    *bounds_ = from.bounds;
}

const Bounds& Mesh::bounds() {
    Bounds& bounds = *bounds_;
    if (bounds.valid) return bounds;
    vertexloops::Extent all;
    if (isPackedToShow_) vertexloops::measure(packedToShow_.data(), vertexCount, all);
    else vertexloops::measure(vertexX.data(), vertexY.data(), vertexZ.data(), vertexCount, all);
    bounds.minX = (int16_t)all.lowest[0];
    bounds.maxX = (int16_t)all.highest[0];
    bounds.minY = (int16_t)all.lowest[1];
    bounds.maxY = (int16_t)all.highest[1];
    bounds.minZ = (int16_t)all.lowest[2];
    bounds.maxZ = (int16_t)all.highest[2];
    bounds.radius = (int16_t)wholeRootUp(all.radius);
    bounds.reach = (int16_t)wholeRootUp(all.reach);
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
    needVertices();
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
