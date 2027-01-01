// Not in the original: animates a model with one matrix for each of its bones, instead of moving the vertices again for every
// change of the animation (posing::transform). The changes are put together in the matrices, and only at the end is each vertex
// moved, once, which takes a PlayStation 2 about half as long. posing::transform rounds after each change, so the results differ
// a little. For the SD profile for consoles only.
#ifndef RT4_PARTPOSER_H
#define RT4_PARTPOSER_H

#include <cstdint>
#include <vector>

#include "graphics/Posing.h"

namespace rt4 {

class PartPoser {
public:
    void begin(const posing::Body& body);
    void stop() { isOn_ = false; }
    bool isOn() const { return isOn_; }
    bool isAllowed = true;  // or the client does it in the usual way

    // ORIGIN, MOVE, ROTATE or SCALE of all vertices of these bones
    void change(ModelPivot& pivot, int type, ArrayView<const uint8_t> bones, int x, int y, int z);
    // Moves the vertices. More changes can follow.
    void finish();

    struct alignas(16) Vector {
        float x, y, z, w;
    };

private:
    struct Matrix {
        Vector columns[4];
    };
    struct Bone {
        bool hasSum, isMoved;
    };
    posing::Body body_ = {nullptr, nullptr, nullptr, nullptr, nullptr};
    bool isOn_ = false;
    std::vector<Bone> bones_;
    std::vector<uint8_t> moved_;   // the bones that are, in no order
    std::vector<float> matrices_;  // of each bone, if it is moved
    std::vector<float> sums_;      // a Vector of each bone: its vertices before the changes added up, and how many there are

    // Memory on the console may begin at any multiple of 8, but the vector unit's needs one of 16: they have room for that.
    template <typename Item>
    static Item* aligned(std::vector<float>& items) { return reinterpret_cast<Item*>((reinterpret_cast<uintptr_t>(items.data()) + 15) & ~(uintptr_t)15); }
    const Vector& sumOf(int bone);
    Matrix& matrixOf(int bone);
};

} // namespace rt4

#endif
