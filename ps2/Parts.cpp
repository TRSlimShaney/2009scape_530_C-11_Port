#include "Parts.h"

#include <algorithm>
#include <map>

#include "core/MathUtils.h"

namespace ps2 {

namespace {

enum { ORIGIN, MOVE, ROTATE, SCALE };

// Each of "count" vectors through the matrix: x, y and z of it. Their w says how much of the last column is added, and stays.
void turn(const Vector* columns, Vector* vectors, int count) {
#ifdef _EE
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lqc2 $vf1, 0(%[columns])\n\t"
        "lqc2 $vf2, 16(%[columns])\n\t"
        "lqc2 $vf3, 32(%[columns])\n\t"
        "lqc2 $vf4, 48(%[columns])\n"
        "1:\n\t"
        "lqc2 $vf5, 0(%[vectors])\n\t"
        "addiu %[count], %[count], -1\n\t"
        "vmulax.xyz $ACC, $vf1, $vf5x\n\t"
        "vmadday.xyz $ACC, $vf2, $vf5y\n\t"
        "vmaddaz.xyz $ACC, $vf3, $vf5z\n\t"
        "vmaddw.xyz $vf5, $vf4, $vf5w\n\t"
        "sqc2 $vf5, 0(%[vectors])\n\t"
        "bnez %[count], 1b\n\t"
        "addiu %[vectors], %[vectors], 16\n\t"
        ".set pop"
        : [vectors] "+r"(vectors), [count] "+r"(count)
        : [columns] "r"(columns)
        : "memory");
#else
    for (int i = 0; i < count; i++) {
        const Vector v = vectors[i];
        vectors[i].x = columns[0].x * v.x + columns[1].x * v.y + columns[2].x * v.z + columns[3].x * v.w;
        vectors[i].y = columns[0].y * v.x + columns[1].y * v.y + columns[2].y * v.z + columns[3].y * v.w;
        vectors[i].z = columns[0].z * v.x + columns[1].z * v.y + columns[2].z * v.z + columns[3].z * v.w;
    }
#endif
}

// Vertices through the matrix, to their places. The last column has HALF added: with that the whole number's lower 16 bits
// are the nearest number to the result, below 0 too.
const float HALF = 65536.5f;
void turnVertices(const Vector* columns, const Vertex* from, const uint16_t* places, int count, Vertex* to) {
#ifdef _EE

    const Vertex* const end = from + count;
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lqc2 $vf1, 0(%[columns])\n\t"
        "lqc2 $vf2, 16(%[columns])\n\t"
        "lqc2 $vf3, 32(%[columns])\n\t"
        "lqc2 $vf4, 48(%[columns])\n"
        "1:\n\t"
        "ld $8, 0(%[from])\n\t"
        "lhu $10, 0(%[places])\n\t"
        "pextlh $8, $8, $0\n\t"
        "addiu %[from], %[from], 8\n\t"
        "psraw $8, $8, 16\n\t"
        "sll $10, $10, 3\n\t"
        "qmtc2 $8, $vf5\n\t"
        "addu $10, $10, %[to]\n\t"
        "vitof0.xyz $vf5, $vf5\n\t"
        "addiu %[places], %[places], 2\n\t"
        "vmulax.xyz $ACC, $vf1, $vf5x\n\t"
        "vmadday.xyz $ACC, $vf2, $vf5y\n\t"
        "vmaddaz.xyz $ACC, $vf3, $vf5z\n\t"
        "vmaddw.xyz $vf6, $vf4, $vf0w\n\t"
        "vftoi0.xyz $vf6, $vf6\n\t"
        "qmfc2 $9, $vf6\n\t"
        "ppach $9, $0, $9\n\t"
        "bne %[from], %[end], 1b\n\t"
        "sd $9, 0($10)\n\t"
        ".set pop"
        : [from] "+r"(from), [places] "+r"(places)
        : [columns] "r"(columns), [to] "r"(to), [end] "r"(end)
        : "$8", "$9", "$10", "memory");
#else
    for (int i = 0; i < count; i++) {
        const float x = from[i].x, y = from[i].y, z = from[i].z;
        Vertex& put = to[places[i]];
        put.x = (int16_t)(int)(columns[0].x * x + columns[1].x * y + columns[2].x * z + columns[3].x);
        put.y = (int16_t)(int)(columns[0].y * x + columns[1].y * y + columns[2].y * z + columns[3].y);
        put.z = (int16_t)(int)(columns[0].z * x + columns[1].z * y + columns[2].z * z + columns[3].z);
    }
#endif
}

} // namespace

Parts::Parts(const int16_t* vertices, int count, const uint16_t* bones, const int16_t* sources) {
    const int boneCount = bones[0];
    const uint16_t* const all = bones + 2 + boneCount;
    std::vector<bool> isPlaced((size_t)count, false);
    const auto add = [&](int vertex) {
        const int16_t* const from = vertices + vertex * 3;
        Vertex to;
        to.x = from[0];
        to.y = from[1];
        to.z = from[2];
        to.unused = 0;
        vertices_.push_back(to);
        places_.push_back((uint16_t)vertex);
        isPlaced[(size_t)vertex] = true;
    };
    for (int bone = 0; bone < boneCount; bone++) {
        ofBone_.push_back((uint16_t)parts_.size());
        std::map<int, std::vector<int>> bySources;
        for (const uint16_t* vertex = all + bones[1 + bone]; vertex < all + bones[2 + bone]; vertex++) bySources[sources == nullptr ? ALL : sources[*vertex]].push_back(*vertex);
        for (const auto& each : bySources) {
            parts_.push_back({(int)vertices_.size(), (int)each.second.size(), each.first});
            for (const int vertex : each.second) add(vertex);
        }
    }
    ofBone_.push_back((uint16_t)parts_.size());
    const int moved = (int)vertices_.size();
    for (int i = 0; i < count; i++) if (!isPlaced[(size_t)i]) add(i);
    if (moved != count) parts_.push_back({moved, count - moved, 0});  // of no bone: they stay where they are
    sums_.resize(parts_.size() * 4 + 4);
    matrices_.resize(parts_.size() * 16 + 4);
    Vector* const sums = aligned<Vector>(sums_);
    for (size_t i = 0; i < parts_.size(); i++) {
        int sum[3] = {0, 0, 0};
        for (int k = parts_[i].first; k < parts_[i].first + parts_[i].count; k++) {
            sum[0] += vertices_[(size_t)k].x;
            sum[1] += vertices_[(size_t)k].y;
            sum[2] += vertices_[(size_t)k].z;
        }
        sums[i] = {(float)sum[0], (float)sum[1], (float)sum[2], (float)parts_[i].count};
    }
}

bool Parts::canPose(const scene::Change* changes, int count) {
    return std::none_of(changes, changes + count, [](const scene::Change& change) { return change.matrixAt != 0; });
}

void Parts::pose(const uint8_t* file, const scene::Change* changes, int count, Vertex* to) {
    const Vector* const sums = aligned<Vector>(sums_);
    Matrix* const matrices = aligned<Matrix>(matrices_);
    for (size_t i = 0; i < parts_.size(); i++) matrices[i] = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
    float pivotX = 0, pivotY = 0, pivotZ = 0;
    for (int c = 0; c < count; c++) {
        const scene::Change& change = changes[c];
        const uint8_t* const bones = file + change.bonesAt;
        const int boneCount = (int)change.bones;
        if (change.type == ORIGIN) {
            // The middle of what is there now: that of a part moves as its vertices do.
            float x = 0, y = 0, z = 0, vertices = 0;
            forParts(bones, boneCount, change.mask, [&](size_t part) {
                Vector sum = sums[part];
                turn(matrices[part].columns, &sum, 1);
                x += sum.x;
                y += sum.y;
                z += sum.z;
                vertices += sum.w;
            });
            pivotX = (float)change.x;
            pivotY = (float)change.y;
            pivotZ = (float)change.z;
            if (vertices == 0) continue;
            const float part = 1 / vertices;
            pivotX += (float)(int)(x * part);  // whole numbers, as in the client
            pivotY += (float)(int)(y * part);
            pivotZ += (float)(int)(z * part);
        } else if (change.type == MOVE) {
            forParts(bones, boneCount, change.mask, [&](size_t part) {
                Vector& last = matrices[part].columns[3];
                last.x += (float)change.x;
                last.y += (float)change.y;
                last.z += (float)change.z;
            });
        } else {
            Matrix by = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {-pivotX, -pivotY, -pivotZ, 1}}};
            Vector* const columns = by.columns;
            if (change.type == SCALE) {
                const float x = (float)change.x / 128, y = (float)change.y / 128, z = (float)change.z / 128;
                columns[0].x = x;
                columns[1].y = y;
                columns[2].z = z;
                columns[3].x *= x;
                columns[3].y *= y;
                columns[3].z *= z;
            } else {  // around the z axis, then x, then y
                const auto around = [&](int angle, float Vector::*a, float Vector::*b) {
                    if (angle == 0) return;
                    const float sin = (float)rt4::MathUtils::sin.at(angle) / 65536, cos = (float)rt4::MathUtils::cos.at(angle) / 65536;
                    for (int i = 0; i < 4; i++) {
                        const float wasA = columns[i].*a, wasB = columns[i].*b;
                        columns[i].*a = wasB * sin + wasA * cos;
                        columns[i].*b = wasB * cos - wasA * sin;
                    }
                };
                around(change.z, &Vector::x, &Vector::y);
                around(change.x, &Vector::z, &Vector::y);
                around(change.y, &Vector::x, &Vector::z);
            }
            columns[3].x += pivotX;
            columns[3].y += pivotY;
            columns[3].z += pivotZ;
            forParts(bones, boneCount, change.mask, [&](size_t part) { turn(columns, matrices[part].columns, 4); });
        }
    }
    for (size_t i = 0; i < parts_.size(); i++) {
        const Part& part = parts_[i];
        if (part.count == 0) continue;
        Vector& last = matrices[i].columns[3];
        last.x += HALF;
        last.y += HALF;
        last.z += HALF;
        turnVertices(matrices[i].columns, &vertices_[(size_t)part.first], &places_[(size_t)part.first], part.count, to);
    }
}

} // namespace ps2
