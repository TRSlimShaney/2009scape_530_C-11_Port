// Animates the models of a scene as the client does, with its own code (src/graphics/Posing), to see how long that takes.
#ifndef RT4_PS2_POSES_H
#define RT4_PS2_POSES_H

#include <cstdint>
#include <vector>

#include "Parts.h"
#include "SceneFile.h"

namespace ps2 {

class Poses {
public:
    explicit Poses(const void* file);

    // All of them: the vertices are unpacked, moved for each change of the animation, and packed again.
    void run();
    int wrong() const;  // how many of the last run came out differently than in the client

    // The same with one matrix for each part (Parts.h)
    void runByParts();
    struct Difference {
        int most = 0;         // of any vertex, along any axis; 128 are a tile
        int other = 0;        // vertices that aren't in the same place
        int more = 0;         // and by more than 1
        int asBefore = 0;     // poses that have to be done the client's way
    };
    Difference difference() const;  // of its last run to the client

    int count() const { return count_; }
    int vertices = 0, changes = 0;  // of all together

private:
    const uint8_t* const file_;
    const scene::Pose* const poses_;
    const int count_;
    std::vector<int> x_, y_, z_;
    std::vector<int16_t> results_;  // of all
    std::vector<Parts> parts_;      // of each pose, though many are of the same model
    std::vector<Vertex> byParts_;

    template <typename Item>
    const Item* items(uint32_t at) const { return at == 0 ? nullptr : reinterpret_cast<const Item*>(file_ + at); }
};

} // namespace ps2

#endif
