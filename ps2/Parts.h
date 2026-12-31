// Animates a model with one matrix for each of its parts, instead of moving its vertices again for every change of the
// animation as the client does (src/graphics/Posing). The changes are put together in the matrices, and only then is each
// vertex turned, once, by vector unit 0. The client rounds after each change, so that the results differ a little.
#ifndef RT4_PS2_PARTS_H
#define RT4_PS2_PARTS_H

#include <cstddef>
#include <cstdint>
#include <vector>

#include "SceneFile.h"

namespace ps2 {

struct alignas(16) Vector {
    float x, y, z, w;
};

struct Vertex {
    alignas(8) int16_t x;
    int16_t y, z, unused;
};

class Parts {
public:
    // What can be made ahead for a model, as "bones" (the block of a BoneGroups) and "sources" (or null) have it
    Parts(const int16_t* vertices, int count, const uint16_t* bones, const int16_t* sources);

    // Every vertex after these changes, in the order that the model has them
    void pose(const uint8_t* file, const scene::Change* changes, int count, Vertex* to);
    static bool canPose(const scene::Change* changes, int count);  // not with a matrix of its own

private:
    struct Part {  // the vertices that always move together
        int first, count;
        int sources;
    };
    struct Matrix {
        Vector columns[4];
    };
    std::vector<Part> parts_;
    std::vector<uint16_t> ofBone_;  // where the parts of each bone begin, and the end
    std::vector<Vertex> vertices_;  // one part after the other
    std::vector<uint16_t> places_;  // where each of them belongs
    std::vector<float> sums_;       // a Vector of each part, with how many there are
    std::vector<float> matrices_;   // a Matrix of each part

    template <typename Function>
    void forParts(const uint8_t* bones, int count, int mask, Function function) {
        for (int i = 0; i < count; i++) {
            if ((size_t)bones[i] + 1 >= ofBone_.size()) continue;
            for (int part = ofBone_[bones[i]]; part < ofBone_[bones[i] + 1u]; part++) {
                if (mask == ALL || (mask & parts_[(size_t)part].sources) != 0) function((size_t)part);
            }
        }
    }
    static const int ALL = 65535;

    // Memory on the console may begin at any multiple of 8, but the vector unit's needs one of 16: they have room for that.
    template <typename Item>
    static Item* aligned(std::vector<float>& items) { return reinterpret_cast<Item*>((reinterpret_cast<uintptr_t>(items.data()) + 15) & ~(uintptr_t)15); }
};

} // namespace ps2

#endif
