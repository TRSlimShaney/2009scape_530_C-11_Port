// Not in the original: animates a model with one matrix for each of its bones, instead of moving the vertices again for every
// change of the animation (posing::transform). The changes are put together in the matrices, and only at the end is each vertex
// moved, once, which takes a PlayStation 2 about half as long. posing::transform rounds after each change, so the results differ
// a little. For the SD profile for consoles only.
//
// Most bones move exactly as others do: of the fifty that an animation usually moves, about seventeen differ. They are in groups
// with one matrix each, which are only split where a change is for some of a group. To find the group of every bone again for
// each change would take longer than all else. So what an AnimBase can only move together of the bones that a model has is one
// unit from the start, and what the model doesn't have is left out (Plan). Most people have the same bones and share a plan.
#ifndef RT4_PARTPOSER_H
#define RT4_PARTPOSER_H

#include <cstdint>
#include <memory>
#include <vector>

#include "graphics/Posing.h"

namespace rt4 {

struct AnimBase;

// Who takes turns at being animated (KeptPose). Distances are as in PathingEntity::isFarAway, where a player at 1600 is 65 pixels tall.
class PoseTurns {
public:
    enum { SOME = 16, MANY = 32 };  // people in a picture: with no more than the first nobody does
    enum { FAR = 1100, NEARER = 750 };

    // For each who is drawn: how many were in the picture before this one
    int count(int picture) {
        if (picture != picture_) {
            before_ = count_;
            count_ = 0;
            picture_ = picture;
        }
        count_++;
        return before_;
    }
    int next() { return next_ ^= 1; }  // the turn of someone new

private:
    int picture_ = -1, count_ = 0, before_ = 0, next_ = 0;
};

class PartPoser {
public:
    PoseTurns turns;
    // base: has the groups of bones that the changes will be for. Without one each bone is its own unit, by its number.
    void begin(const posing::Body& body, const AnimBase* base = nullptr);
    void begin(uint64_t* vertices, const uint16_t* bones, const AnimBase* base = nullptr);  // x, y, z and 0 of each vertex in 16 bits (Mesh::packedToShow)
    ArrayView<const uint8_t> unitsIn(int group) const { return ArrayView<const uint8_t>(plan_->inGroups.data() + plan_->groupStarts[(size_t)group], plan_->groupStarts[(size_t)group + 1] - plan_->groupStarts[(size_t)group]); }  // of the base
    void stop() { isOn_ = false; }
    bool isOn() const { return isOn_; }
    bool isAllowed = true;  // or the client does it in the usual way

    // ORIGIN, MOVE, ROTATE or SCALE of all vertices of these units
    void change(ModelPivot& pivot, int type, ArrayView<const uint8_t> units, int x, int y, int z);
    // Moves the vertices. More changes can follow.
    void finish();

    struct alignas(16) Vector {
        float x, y, z, w;
    };

private:
    struct Matrix {
        Vector columns[4];
    };
    enum : uint16_t { NONE = 0xFFFF, STILL = 0 };  // the group of a unit without vertices, and the one of those that weren't moved
    struct Group {
        int units;
        int asked;      // of these, by the change that is being made
        uint16_t next;  // where those are after it
    };
    struct Plan {
        int base = -1;  // its id
        uint64_t has[4] = {0, 0, 0, 0};  // a bit for each bone that has vertices
        uint32_t used = 0;
        std::vector<uint8_t> bones;  // of each unit, one unit after the other
        std::vector<uint16_t> starts;
        std::vector<uint8_t> inGroups;  // the units of each group
        std::vector<uint16_t> groupStarts;
    };
    enum { MOST_PLANS = 64 };  // of up to 2 KB each; a busy square has more than a hundred in some minutes
    std::vector<std::unique_ptr<Plan>> plans_;
    std::unique_ptr<Plan> single_;  // without a base
    const Plan* plan_ = nullptr;
    uint32_t uses_ = 0;

    posing::Body body_ = {nullptr, nullptr, nullptr, nullptr, nullptr};
    uint64_t* packed_ = nullptr;  // or the body has its vertices
    bool isOn_ = false;
    uint16_t groupOf_[256];       // of each unit that there could be
    std::vector<uint8_t> own_;    // the units with vertices, which are all if there is a plan
    std::vector<uint8_t> summed_;
    Group groups_[257];            // STILL, and no more than one for each unit
    int groupCount_ = 0;
    std::vector<float> matrices_;  // of each group but STILL
    std::vector<float> sums_;      // a Vector of each unit: its vertices before the changes added up, and how many there are

    // Memory on the console may begin at any multiple of 8, but the vector unit's needs one of 16: they have room for that.
    template <typename Item>
    static Item* aligned(std::vector<float>& items) { return reinterpret_cast<Item*>((reinterpret_cast<uintptr_t>(items.data()) + 15) & ~(uintptr_t)15); }
    const Vector& sumOf(int unit);
    void start(const uint16_t* bones, const AnimBase* base);
    const Plan& planFor(const uint64_t (&has)[4], const AnimBase& base);
    template <typename Function>
    void forBones(int unit, Function function) const;
    void startGroups();
    template <typename First, typename Further>
    void changeGroups(ArrayView<const uint8_t> units, First first, Further further);
};

} // namespace rt4

#endif
