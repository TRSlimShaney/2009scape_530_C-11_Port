#ifndef RT4_ANIMFRAMESET_H
#define RT4_ANIMFRAMESET_H

#include <cstdint>
#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Object.h"

namespace rt4 {

class Js5;

namespace transformation {
enum Type { ORIGIN = 0, MOVE = 1, ROTATE = 2, SCALE = 3, ALPHA = 5, COLOR = 7 };
}

// The parts of a model that can be moved, and in which way each
struct AnimBase : Object {
    struct Group {
        int type;  // of transformation
        bool movesShadow;
        int parts;  // of a body that have it, a bit each
        UniqueArray<int> bones;
    };
    const int id;
    UniqueArray<Group> groups;

    AnimBase(int id, const Array<int8_t>& bytes);
};

struct AnimFrame : Object {
    struct Move {
        int16_t group;
        int16_t x, y, z;
        int16_t origin;  // the group that it goes around, or -1 if it is the same as before
        int8_t flags;
    };
    const Ref<AnimBase> base;
    std::vector<Move> moves;  // by group
    bool changesAlpha = false, changesColors = false;

    AnimFrame(const Array<int8_t>& bytes, const Ref<AnimBase>& base);
};

struct AnimFrameset : Object {
    UniqueArray<Ref<AnimFrame>> frames;  // some may be null

    static Ref<AnimFrameset> create(const Ref<Js5>& animsArchive, const Ref<Js5>& basesArchive, int id);  // null if it isn't there (yet)
};

} // namespace rt4

#endif
