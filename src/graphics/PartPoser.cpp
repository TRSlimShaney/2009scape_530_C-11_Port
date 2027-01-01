#include "graphics/PartPoser.h"

#include <algorithm>

#include "core/MathUtils.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

using namespace transformation;

namespace {

typedef PartPoser::Vector Vector;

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

// These vertices of the body through the matrix. The last column has HALF added: cut off to a whole number, and with that
// taken away again, it is the nearest number to the result, below 0 too.
const int ABOVE = 65536;
const float HALF = 65536.5f;
void turnVertices(const Vector* columns, const uint16_t* vertices, const uint16_t* end, int* xs, int* ys, int* zs) {
#ifdef _EE
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lqc2 $vf1, 0(%[columns])\n\t"
        "lqc2 $vf2, 16(%[columns])\n\t"
        "lqc2 $vf3, 32(%[columns])\n\t"
        "lqc2 $vf4, 48(%[columns])\n\t"
        "lui $15, 1\n\t"  // ABOVE, four times
        "pextlw $15, $15, $15\n\t"
        "pcpyld $15, $15, $15\n"
        "1:\n\t"
        "lhu $8, 0(%[vertices])\n\t"
        "addiu %[vertices], %[vertices], 2\n\t"
        "sll $8, $8, 2\n\t"
        "addu $9, $8, %[xs]\n\t"
        "addu $10, $8, %[ys]\n\t"
        "addu $11, $8, %[zs]\n\t"
        "lw $12, 0($9)\n\t"
        "lw $13, 0($10)\n\t"
        "lw $14, 0($11)\n\t"
        "pextlw $12, $13, $12\n\t"
        "pcpyld $12, $14, $12\n\t"
        "qmtc2 $12, $vf5\n\t"
        "vitof0.xyz $vf5, $vf5\n\t"
        "vmulax.xyz $ACC, $vf1, $vf5x\n\t"
        "vmadday.xyz $ACC, $vf2, $vf5y\n\t"
        "vmaddaz.xyz $ACC, $vf3, $vf5z\n\t"
        "vmaddw.xyz $vf6, $vf4, $vf0w\n\t"
        "vftoi0.xyz $vf6, $vf6\n\t"
        "qmfc2 $12, $vf6\n\t"
        "psubw $12, $12, $15\n\t"
        "sw $12, 0($9)\n\t"
        "dsra32 $13, $12, 0\n\t"
        "pcpyud $14, $12, $12\n\t"
        "sw $13, 0($10)\n\t"
        "bne %[vertices], %[end], 1b\n\t"
        "sw $14, 0($11)\n\t"
        ".set pop"
        : [vertices] "+r"(vertices)
        : [columns] "r"(columns), [end] "r"(end), [xs] "r"(xs), [ys] "r"(ys), [zs] "r"(zs)
        : "$8", "$9", "$10", "$11", "$12", "$13", "$14", "$15", "memory");
#else
    for (; vertices < end; vertices++) {
        int &toX = xs[*vertices], &toY = ys[*vertices], &toZ = zs[*vertices];
        const float x = (float)toX, y = (float)toY, z = (float)toZ;
        toX = (int)(columns[0].x * x + columns[1].x * y + columns[2].x * z + columns[3].x) - ABOVE;
        toY = (int)(columns[0].y * x + columns[1].y * y + columns[2].y * z + columns[3].y) - ABOVE;
        toZ = (int)(columns[0].z * x + columns[1].z * y + columns[2].z * z + columns[3].z) - ABOVE;
    }
#endif
}

} // namespace

void PartPoser::begin(const posing::Body& body) {
    body_ = body;
    isOn_ = true;
    moved_.clear();
    const size_t count = body.bones[0];
    bones_.assign(count, {false, false});
    if (sums_.size() < count * 4 + 4) {
        sums_.resize(count * 4 + 4);
        matrices_.resize(count * 16 + 4);
    }
}

const Vector& PartPoser::sumOf(int bone) {
    Vector& sum = aligned<Vector>(sums_)[bone];
    if (!bones_[(size_t)bone].hasSum) {
        bones_[(size_t)bone].hasSum = true;
        const uint16_t* const all = body_.bones + 2 + body_.bones[0];
        const uint16_t *const first = all + body_.bones[1 + bone], *const end = all + body_.bones[2 + bone];
        int x = 0, y = 0, z = 0;
        for (const uint16_t* vertex = first; vertex < end; vertex++) {
            x += body_.x[*vertex];
            y += body_.y[*vertex];
            z += body_.z[*vertex];
        }
        sum = {(float)x, (float)y, (float)z, (float)(end - first)};
    }
    return sum;
}

PartPoser::Matrix& PartPoser::matrixOf(int bone) {
    Matrix& matrix = aligned<Matrix>(matrices_)[bone];
    if (!bones_[(size_t)bone].isMoved) {
        bones_[(size_t)bone].isMoved = true;
        moved_.push_back((uint8_t)bone);
        matrix = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}}};
    }
    return matrix;
}

void PartPoser::change(ModelPivot& pivot, int type, ArrayView<const uint8_t> bones, int x, int y, int z) {
    // More than half of the bones that are asked for have no vertices in a usual model: they are those of others.
    const int count = body_.bones[0];
    const uint16_t* const starts = body_.bones + 1;
    const auto isIn = [=](int bone) { return bone < count && starts[bone] < starts[bone + 1]; };
    if (type == ORIGIN) {
        // The middle of what is there now: that of a bone's vertices moves as they do.
        Vector all = {0, 0, 0, 0};
        for (const int bone : bones) {
            if (!isIn(bone)) continue;
            Vector sum = sumOf(bone);
            if (bones_[(size_t)bone].isMoved) turn(matrixOf(bone).columns, &sum, 1);
            all.x += sum.x;
            all.y += sum.y;
            all.z += sum.z;
            all.w += sum.w;
        }
        pivot.x = x;
        pivot.y = y;
        pivot.z = z;
        if (all.w == 0) return;
        const float part = 1 / all.w;
        pivot.x += (int)(all.x * part);
        pivot.y += (int)(all.y * part);
        pivot.z += (int)(all.z * part);
    } else if (type == MOVE) {
        for (const int bone : bones) {
            if (!isIn(bone)) continue;
            Vector& last = matrixOf(bone).columns[3];
            last.x += (float)x;
            last.y += (float)y;
            last.z += (float)z;
        }
    } else if (type == ROTATE || type == SCALE) {
        Vector columns[4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {(float)-pivot.x, (float)-pivot.y, (float)-pivot.z, 1}};
        if (type == SCALE) {
            columns[0].x = (float)x / 128;
            columns[1].y = (float)y / 128;
            columns[2].z = (float)z / 128;
            columns[3].x *= columns[0].x;
            columns[3].y *= columns[1].y;
            columns[3].z *= columns[2].z;
        } else {  // as in posing::Rotation
            const auto around = [&columns](int angle, float Vector::*a, float Vector::*b) {
                if (angle == 0) return;
                const float sin = (float)MathUtils::sin.at(angle) / 65536, cos = (float)MathUtils::cos.at(angle) / 65536;
                for (Vector& column : columns) {
                    const float wasA = column.*a, wasB = column.*b;
                    column.*a = wasB * sin + wasA * cos;
                    column.*b = wasB * cos - wasA * sin;
                }
            };
            around(z, &Vector::x, &Vector::y);
            around(x, &Vector::z, &Vector::y);
            around(y, &Vector::x, &Vector::z);
        }
        columns[3].x += (float)pivot.x;
        columns[3].y += (float)pivot.y;
        columns[3].z += (float)pivot.z;
        for (const int bone : bones) {
            if (!isIn(bone)) continue;
            if (bones_[(size_t)bone].isMoved) turn(columns, aligned<Matrix>(matrices_)[bone].columns, 4);
            else std::copy(columns, columns + 4, matrixOf(bone).columns);
        }
    }
}

void PartPoser::finish() {
    const uint16_t* const all = body_.bones + 2 + body_.bones[0];
    for (const int bone : moved_) {
        const uint16_t *const first = all + body_.bones[1 + bone], *const end = all + body_.bones[2 + bone];
        bones_[(size_t)bone].isMoved = false;
        Vector* const columns = aligned<Matrix>(matrices_)[bone].columns;
        columns[3].x += HALF;
        columns[3].y += HALF;
        columns[3].z += HALF;
        turnVertices(columns, first, end, body_.x, body_.y, body_.z);
    }
    moved_.clear();
    for (Bone& bone : bones_) bone.hasSum = false;
}

} // namespace rt4
