// Animates the models of a scene as the client does, with its own code (src/graphics/Posing), to see how long that takes.
#ifndef RT4_PS2_POSES_H
#define RT4_PS2_POSES_H

#include <cstdint>
#include <vector>

#include "SceneFile.h"

namespace ps2 {

class Poses {
public:
    explicit Poses(const void* file);

    // All of them: the vertices are unpacked, moved for each change of the animation, and packed again.
    void run();
    int wrong() const;  // how many of the last run came out differently than in the client

    int count() const { return count_; }
    int vertices = 0, changes = 0;  // of all together

private:
    const uint8_t* const file_;
    const scene::Pose* const poses_;
    const int count_;
    std::vector<int> x_, y_, z_;
    std::vector<int16_t> results_;  // of all

    template <typename Item>
    const Item* items(uint32_t at) const { return at == 0 ? nullptr : reinterpret_cast<const Item*>(file_ + at); }
};

} // namespace ps2

#endif
