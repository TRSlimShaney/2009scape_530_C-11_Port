// Moves the same made-up model by posing::transform and by PartPoser, and tells how far apart the results are. For test_core,
// and for a PlayStation 2, whose vector unit does the second (ps2/client).
#ifndef RT4_TESTS_POSECHECK_H
#define RT4_TESTS_POSECHECK_H

#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <vector>

#include "graphics/AnimFrameset.h"
#include "graphics/PartPoser.h"
#include "graphics/VertexLoops.h"

struct PoseCheck {
    int most = 0;   // of any vertex, along any axis; 128 are a tile
    int other = 0;  // coordinates that aren't the same
    int all = 0;
    int packed = 0;  // coordinates that came out in another way in 16 bits; only the rounding could be another
    int moved = 0;  // by the changes, so that nothing that does nothing passes

    PoseCheck() {
        enum { BONES = 40, OF_EACH = 9, VERTICES = BONES * OF_EACH + 5 };  // the last five are of no bone
        uint32_t seed = 12345;
        const auto random = [&seed](int from, int to) {
            seed = seed * 1103515245u + 12345u;
            return from + (int)((seed >> 16) % (uint32_t)(to - from + 1));
        };
        std::vector<uint16_t> bones = {BONES};
        for (int i = 0; i <= BONES; i++) bones.push_back((uint16_t)(i * OF_EACH));
        for (int i = 0; i < BONES * OF_EACH; i++) bones.push_back((uint16_t)(i * 7 % (BONES * OF_EACH)));  // each once, in no order
        std::vector<int> before[3], usual[3], byParts[3];
        for (std::vector<int>& axis : before) for (int i = 0; i < VERTICES; i++) axis.push_back(random(-200, 200));
        for (int i = 0; i < 3; i++) usual[i] = byParts[i] = before[i];
        const rt4::posing::Body usualBody = {usual[0].data(), usual[1].data(), usual[2].data(), bones.data(), nullptr};
        const rt4::posing::Body body = {byParts[0].data(), byParts[1].data(), byParts[2].data(), bones.data(), nullptr};
        rt4::ModelPivot usualPivot, pivot;
        rt4::PartPoser poser, packedPoser;
        poser.begin(body);
        std::vector<uint64_t> inBits((size_t)VERTICES);
        rt4::vertexloops::pack(before[0].data(), before[1].data(), before[2].data(), VERTICES, inBits.data());
        rt4::ModelPivot packedPivot;
        packedPoser.begin(inBits.data(), bones.data());
        const auto change = [&](int type, const std::vector<uint8_t>& of, int x, int y, int z) {
            const rt4::ArrayView<const uint8_t> view(of.data(), (int)of.size());
            rt4::posing::transform(usualBody, usualPivot, type, view, x, y, z, rt4::posing::ALL_PARTS, nullptr, 0);
            poser.change(pivot, type, view, x, y, z);
            packedPoser.change(packedPivot, type, view, x, y, z);
        };
        for (int i = 0; i < 8; i++) {
            std::vector<uint8_t> some;
            for (int bone = random(0, 4); bone < BONES + 2; bone += random(1, 9)) some.push_back((uint8_t)bone);  // and some that it doesn't have
            change(rt4::transformation::ORIGIN, {(uint8_t)random(0, BONES - 1)}, random(-9, 9), 0, random(-9, 9));
            if (i % 3 == 0) change(rt4::transformation::MOVE, some, random(-20, 20), random(-20, 20), random(-20, 20));
            else if (i % 8 == 1) change(rt4::transformation::SCALE, some, random(110, 140), 128, random(110, 140));
            else change(rt4::transformation::ROTATE, some, random(0, 2047), i % 2 * random(0, 2047), random(0, 2047));
            if (i != 4) continue;  // as before a change that it can't do
            poser.finish();
            packedPoser.finish();
        }
        poser.finish();
        packedPoser.finish();
        std::vector<int> unpacked[3];
        for (std::vector<int>& axis : unpacked) axis.resize((size_t)VERTICES);
        rt4::vertexloops::unpack(inBits.data(), VERTICES, unpacked[0].data(), unpacked[1].data(), unpacked[2].data());
        for (const uint64_t vertex : inBits) packed += vertex >> 48 != 0;
        for (int axis = 0; axis < 3; axis++) {
            for (int i = 0; i < VERTICES; i++) {
                const int off = std::abs(usual[axis][(size_t)i] - byParts[axis][(size_t)i]);
                most = std::max(most, off);
                other += off != 0;
                moved += std::abs(usual[axis][(size_t)i] - before[axis][(size_t)i]) > 8;
                packed += unpacked[axis][(size_t)i] != byParts[axis][(size_t)i];
                all++;
            }
        }
    }
};

#endif
