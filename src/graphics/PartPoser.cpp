#include "graphics/PartPoser.h"

#include <algorithm>
#include <array>
#include <map>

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

// The same for packed vertices, two at a time. ABOVE is not in the lower 16 bits of the result.
#ifdef _EE
void turnPacked(const Vector* columns, const uint16_t* from, const uint16_t* to, uint64_t* all) {
    const uint16_t* second = from + ((to - from) & 1 ? 0 : 1);  // the first is done twice if they are odd: both are read before they are written
    __asm__ volatile(
        ".set push\n\t"
        ".set noreorder\n\t"
        "lqc2 $vf1, 0(%[columns])\n\t"
        "lqc2 $vf2, 16(%[columns])\n\t"
        "lqc2 $vf3, 32(%[columns])\n\t"
        "lqc2 $vf4, 48(%[columns])\n\t"
        "vsub.xyzw $vf6, $vf6, $vf6\n\t"  // for the 0 after x, y and z
        "vsub.xyzw $vf8, $vf8, $vf8\n"
        "1:\n\t"
        "lhu $8, 0(%[from])\n\t"
        "lhu $9, 0(%[second])\n\t"
        "addiu %[from], %[second], 2\n\t"
        "addiu %[second], %[second], 4\n\t"
        "sll $8, $8, 3\n\t"
        "sll $9, $9, 3\n\t"
        "addu $8, $8, %[all]\n\t"
        "addu $9, $9, %[all]\n\t"
        "ld $10, 0($8)\n\t"
        "ld $11, 0($9)\n\t"
        "pextlh $10, $10, $0\n\t"
        "pextlh $11, $11, $0\n\t"
        "psraw $10, $10, 16\n\t"
        "psraw $11, $11, 16\n\t"
        "qmtc2 $10, $vf5\n\t"
        "qmtc2 $11, $vf7\n\t"
        "vitof0.xyz $vf5, $vf5\n\t"
        "vitof0.xyz $vf7, $vf7\n\t"
        "vmulax.xyz $ACC, $vf1, $vf5x\n\t"
        "vmadday.xyz $ACC, $vf2, $vf5y\n\t"
        "vmaddaz.xyz $ACC, $vf3, $vf5z\n\t"
        "vmaddw.xyz $vf6, $vf4, $vf0w\n\t"
        "vmulax.xyz $ACC, $vf1, $vf7x\n\t"
        "vmadday.xyz $ACC, $vf2, $vf7y\n\t"
        "vmaddaz.xyz $ACC, $vf3, $vf7z\n\t"
        "vmaddw.xyz $vf8, $vf4, $vf0w\n\t"
        "vftoi0.xyz $vf9, $vf6\n\t"
        "vftoi0.xyz $vf10, $vf8\n\t"
        "qmfc2 $10, $vf9\n\t"
        "qmfc2 $11, $vf10\n\t"
        "ppach $10, $0, $10\n\t"
        "ppach $11, $0, $11\n\t"
        "sd $10, 0($8)\n\t"
        "bne %[from], %[to], 1b\n\t"
        "sd $11, 0($9)\n\t"
        ".set pop"
        : [from] "+r"(from), [second] "+r"(second)
        : [columns] "r"(columns), [to] "r"(to), [all] "r"(all)
        : "$8", "$9", "$10", "$11", "memory");
}
#else
void turnPacked(const Vector* columns, const uint16_t* vertices, const uint16_t* end, uint64_t* all) {
    for (; vertices < end; vertices++) {
        uint64_t& vertex = all[*vertices];
        const float x = (float)(int16_t)vertex, y = (float)(int16_t)(vertex >> 16), z = (float)(int16_t)(vertex >> 32);
        const int toX = (int)(columns[0].x * x + columns[1].x * y + columns[2].x * z + columns[3].x);
        const int toY = (int)(columns[0].y * x + columns[1].y * y + columns[2].y * z + columns[3].y);
        const int toZ = (int)(columns[0].z * x + columns[1].z * y + columns[2].z * z + columns[3].z);
        vertex = (uint64_t)(uint16_t)toX | (uint64_t)(uint16_t)toY << 16 | (uint64_t)(uint16_t)toZ << 32;
    }
}
#endif

} // namespace

void PartPoser::begin(const posing::Body& body, const AnimBase* base) {
    body_ = body;
    packed_ = nullptr;
    start(body.bones, base);
}

void PartPoser::begin(uint64_t* vertices, const uint16_t* bones, const AnimBase* base) {
    body_ = {nullptr, nullptr, nullptr, bones, nullptr};
    packed_ = vertices;
    start(bones, base);
}

void PartPoser::start(const uint16_t* bones, const AnimBase* base) {
    isOn_ = true;
    const int count = std::min<int>(bones[0], 256);
    uint64_t has[4] = {0, 0, 0, 0};
    for (int from = 0; from < count; from += 64) {
        uint64_t bits = 0;
        int last = bones[1 + from];
        for (int bone = from; bone < std::min(from + 64, count); bone++) {
            const int next = bones[2 + bone];
            bits |= (uint64_t)(next != last) << (bone - from);
            last = next;
        }
        has[from / 64] = bits;
    }
    own_.clear();
    if (base != nullptr) {
        plan_ = &planFor(has, *base);
        for (size_t unit = 0; unit + 1 < plan_->starts.size(); unit++) own_.push_back((uint8_t)unit);
    } else {
        if (!single_) {
            single_.reset(new Plan());
            for (int bone = 0; bone < 256; bone++) {
                single_->bones.push_back((uint8_t)bone);
                single_->starts.push_back((uint16_t)bone);
            }
            single_->starts.push_back(256);
        }
        plan_ = single_.get();
        std::fill(groupOf_, groupOf_ + 256, +NONE);
        for (int bone = 0; bone < count; bone++) {
            if ((has[bone / 64] >> bone % 64 & 1) != 0) own_.push_back((uint8_t)bone);
        }
    }
    if (sums_.empty()) {
        sums_.resize(256 * 4 + 4);
        matrices_.resize(256 * 16 + 4);
    }
    for (const int unit : own_) groupOf_[unit] = STILL;
    summed_.assign(256, 0);
    startGroups();
}

const PartPoser::Plan& PartPoser::planFor(const uint64_t (&has)[4], const AnimBase& base) {
    uses_++;
    for (const std::unique_ptr<Plan>& plan : plans_) {
        if (plan->base != base.id || !std::equal(has, has + 4, plan->has)) continue;
        plan->used = uses_;
        return *plan;
    }
    if (plans_.size() < MOST_PLANS) plans_.emplace_back();
    std::unique_ptr<Plan>& place = plans_.back() ? *std::min_element(plans_.begin(), plans_.end(), [](const std::unique_ptr<Plan>& a, const std::unique_ptr<Plan>& b) { return a->used < b->used; }) : plans_.back();
    place.reset(new Plan());
    Plan& plan = *place;
    plan.base = base.id;
    plan.used = uses_;
    std::copy(has, has + 4, plan.has);
    // Which groups each bone is in tells its unit: a bit for each group, of which there are at most 255.
    typedef std::array<uint64_t, 4> Bits;
    const int groups = base.groups.length();
    std::vector<Bits> isIn(256, Bits{{0, 0, 0, 0}});
    for (int i = 0; i < groups; i++) {
        if (base.groups[i].type > SCALE) continue;
        for (const uint8_t bone : base.groups[i].bones) isIn[bone][(size_t)i / 64] |= (uint64_t)1 << i % 64;
    }
    std::map<Bits, std::vector<uint8_t>> units;
    for (int bone = 0; bone < 256; bone++) {
        const Bits& its = isIn[(size_t)bone];
        if ((has[bone / 64] >> bone % 64 & 1) != 0 && (its[0] | its[1] | its[2] | its[3]) != 0) units[its].push_back((uint8_t)bone);
    }
    for (const auto& unit : units) {
        plan.starts.push_back((uint16_t)plan.bones.size());
        plan.bones.insert(plan.bones.end(), unit.second.begin(), unit.second.end());
    }
    plan.starts.push_back((uint16_t)plan.bones.size());
    for (int i = 0; i < groups; i++) {
        plan.groupStarts.push_back((uint16_t)plan.inGroups.size());
        uint8_t number = 0;
        for (const auto& unit : units) {
            if ((unit.first[(size_t)i / 64] >> i % 64 & 1) != 0) plan.inGroups.push_back(number);
            number++;
        }
    }
    plan.groupStarts.push_back((uint16_t)plan.inGroups.size());
    plan.bones.shrink_to_fit();
    plan.starts.shrink_to_fit();
    plan.inGroups.shrink_to_fit();
    plan.groupStarts.shrink_to_fit();
    return plan;
}

void PartPoser::startGroups() {
    groups_[STILL] = {(int)own_.size(), 0, STILL};
    groupCount_ = 1;
}

// Calls it with the numbers of each of the unit's bones' vertices: the first, and after the last.
template <typename Function>
void PartPoser::forBones(int unit, Function function) const {
    const uint16_t* const starts = body_.bones + 1;
    const uint16_t* const all = starts + 1 + body_.bones[0];
    for (int i = plan_->starts[(size_t)unit]; i < plan_->starts[(size_t)unit + 1]; i++) {
        const int bone = plan_->bones[(size_t)i];
        function(all + starts[bone], all + starts[bone + 1]);
    }
}

const Vector& PartPoser::sumOf(int unit) {
    Vector& sum = aligned<Vector>(sums_)[unit];
    if (summed_[(size_t)unit]) return sum;
    summed_[(size_t)unit] = 1;
    int x = 0, y = 0, z = 0, count = 0;
    forBones(unit, [&](const uint16_t* vertex, const uint16_t* end) {
        count += (int)(end - vertex);
        for (; vertex < end; vertex++) {
            if (packed_ != nullptr) {
                const uint64_t place = packed_[*vertex];
                x += (int16_t)place;
                y += (int16_t)(place >> 16);
                z += (int16_t)(place >> 32);
            } else {
                x += body_.x[*vertex];
                y += body_.y[*vertex];
                z += body_.z[*vertex];
            }
        }
    });
    sum = {(float)x, (float)y, (float)z, (float)count};
    return sum;
}

// Calls first(matrix) for units that weren't moved yet, whose matrix is to be set, and further(matrix) for others.
template <typename First, typename Further>
void PartPoser::changeGroups(ArrayView<const uint8_t> units, First first, Further further) {
    uint16_t asked[256];  // the groups that the change is for
    int askedCount = 0;
    Group* const groups = groups_;
    for (const int unit : units) {
        const uint16_t group = groupOf_[unit];
        if (group != NONE && groups[group].asked++ == 0) asked[askedCount++] = group;
    }
    bool isSplit = false;
    Matrix* const matrices = aligned<Matrix>(matrices_);
    for (int i = 0; i < askedCount; i++) {
        const int number = asked[i];
        Group& group = groups[number];
        const int count = group.asked;
        group.asked = 0;
        if (number != STILL && count >= group.units) {
            further(matrices[number - 1]);
            continue;
        }
        const int next = groupCount_++;
        group.units -= count;
        group.next = (uint16_t)next;
        groups[next] = {count, 0, (uint16_t)next};
        isSplit = true;
        if (number == STILL) {
            first(matrices[next - 1]);
        } else {
            matrices[next - 1] = matrices[number - 1];
            further(matrices[next - 1]);
        }
    }
    if (!isSplit) return;
    for (const int unit : units) {
        uint16_t& group = groupOf_[unit];
        if (group != NONE) group = groups[group].next;
    }
    for (int i = 0; i < askedCount; i++) groups[asked[i]].next = asked[i];
}

void PartPoser::change(ModelPivot& pivot, int type, ArrayView<const uint8_t> units, int x, int y, int z) {
    if (type == ORIGIN) {
        // The middle of what is there now: that of a unit's vertices moves as they do.
        Vector all = {0, 0, 0, 0}, same = {0, 0, 0, 0};  // of units that come one after the other and are in the same group
        int groupOfSame = STILL;
        const auto add = [](Vector& to, const Vector& one) {
            to.x += one.x;
            to.y += one.y;
            to.z += one.z;
            to.w += one.w;
        };
        const auto addSame = [&] {
            if (groupOfSame != STILL) turn(aligned<Matrix>(matrices_)[groupOfSame - 1].columns, &same, 1);
            add(all, same);
        };
        for (const int unit : units) {
            const int group = groupOf_[unit];
            if (group == NONE) continue;
            if (group != groupOfSame) {
                addSame();
                same = {0, 0, 0, 0};
                groupOfSame = group;
            }
            add(same, sumOf(unit));
        }
        addSame();
        pivot.x = x;
        pivot.y = y;
        pivot.z = z;
        if (all.w == 0) return;
        const float part = 1 / all.w;
        pivot.x += (int)(all.x * part);
        pivot.y += (int)(all.y * part);
        pivot.z += (int)(all.z * part);
    } else if (type == MOVE) {
        const float right = (float)x, down = (float)y, ahead = (float)z;
        changeGroups(units, [=](Matrix& matrix) { matrix = {{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {right, down, ahead, 1}}}; }, [=](Matrix& matrix) {
            Vector& last = matrix.columns[3];
            last.x += right;
            last.y += down;
            last.z += ahead;
        });
    } else if (type == ROTATE || type == SCALE) {
        const float pivotX = (float)pivot.x, pivotY = (float)pivot.y, pivotZ = (float)pivot.z;
        Vector columns[4];
        if (type == SCALE) {
            const float scaleX = (float)x * (1.0f / 128), scaleY = (float)y * (1.0f / 128), scaleZ = (float)z * (1.0f / 128);
            columns[0] = {scaleX, 0, 0, 0};
            columns[1] = {0, scaleY, 0, 0};
            columns[2] = {0, 0, scaleZ, 0};
            columns[3] = {pivotX - scaleX * pivotX, pivotY - scaleY * pivotY, pivotZ - scaleZ * pivotZ, 1};
        } else {  // around z, then x, then y, as in posing::Rotation
            const float PART = 1.0f / 65536;
            const float sinX = (float)MathUtils::sin[x & 2047] * PART, cosX = (float)MathUtils::cos[x & 2047] * PART;
            const float sinY = (float)MathUtils::sin[y & 2047] * PART, cosY = (float)MathUtils::cos[y & 2047] * PART;
            const float sinZ = (float)MathUtils::sin[z & 2047] * PART, cosZ = (float)MathUtils::cos[z & 2047] * PART;
            const float ofX = -sinZ * sinX, ofY = cosZ * sinX;  // what the first two turns make of x and y on the z axis
            columns[0] = {ofX * sinY + cosZ * cosY, -sinZ * cosX, ofX * cosY - cosZ * sinY, 0};
            columns[1] = {ofY * sinY + sinZ * cosY, cosZ * cosX, ofY * cosY - sinZ * sinY, 0};
            columns[2] = {cosX * sinY, -sinX, cosX * cosY, 0};
            columns[3] = {pivotX - columns[0].x * pivotX - columns[1].x * pivotY - columns[2].x * pivotZ, pivotY - columns[0].y * pivotX - columns[1].y * pivotY - columns[2].y * pivotZ,
                          pivotZ - columns[0].z * pivotX - columns[1].z * pivotY - columns[2].z * pivotZ, 1};
        }
        changeGroups(units, [&columns](Matrix& matrix) { std::copy(columns, columns + 4, matrix.columns); }, [&columns](Matrix& matrix) { turn(columns, matrix.columns, 4); });
    }
}

void PartPoser::finish() {
    if (groupCount_ == 1) return;
    Matrix* const matrices = aligned<Matrix>(matrices_);
    for (int i = 0; i + 1 < groupCount_; i++) {
        Vector& last = matrices[i].columns[3];
        last.x += HALF;
        last.y += HALF;
        last.z += HALF;
    }
    for (const int unit : own_) {
        const int group = groupOf_[unit];
        if (group == STILL) continue;
        groupOf_[unit] = STILL;
        const Vector* const columns = matrices[group - 1].columns;
        forBones(unit, [&](const uint16_t* first, const uint16_t* end) {
            if (packed_ != nullptr) turnPacked(columns, first, end, packed_);
            else turnVertices(columns, first, end, body_.x, body_.y, body_.z);
        });
    }
    startGroups();
    std::fill(summed_.begin(), summed_.end(), 0);
}

} // namespace rt4
