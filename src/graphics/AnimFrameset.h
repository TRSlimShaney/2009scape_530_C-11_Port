#ifndef RT4_ANIMFRAMESET_H
#define RT4_ANIMFRAMESET_H

#include <cstdint>
#include <map>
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
        int lastOrigin;  // the last group up to this one that is an ORIGIN, or -1
        UniqueArray<uint8_t> bones;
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

    AnimFrame(const Array<int8_t>& bytes, const Ref<AnimBase>& base) : AnimFrame(bytes.data(), bytes.length(), base) {}
    AnimFrame(const int8_t* bytes, int length, const Ref<AnimBase>& base);
};

// Not in the original: the frames that several sets have unpacked last. In a crowd many do the same, but each is at another
// frame of it.
class RecentFrames : public Object {
public:
    static const int SETS = 64, OF_EACH = 4;  // about 120 KB

    int newSet() { return sets_++; }
    Ref<AnimFrame>& at(int set, int number, bool& isIt);  // the place for that frame, and whether it is there

private:
    struct Place {
        int set = -1, number = -1;
        Ref<AnimFrame> frame;
    };
    Place places_[SETS][OF_EACH];  // a frame can only be in one of them, with the last asked for first
    int sets_ = 0;
};

// The original unpacks all frames at once. Here they stay as they are in the file, which is a third of the size or less, and
// one is unpacked when it is asked for: most sets have many frames of which few are being shown.
class AnimFrameset : public Object {
public:
    typedef std::map<int, Ref<AnimBase>> Bases;  // by their id
    // Null if it isn't there (yet). shared: not in the original, where each set has its own bases. Those of people are nearly
    // always the same.
    static Ref<AnimFrameset> create(Js5& animsArchive, Js5& basesArchive, int id, Bases* shared = nullptr);
    // Not in the original: with none of its frames yet; keep() reads those that are needed. An animation needs a tenth of
    // the frames of its set, as a rule.
    static Ref<AnimFrameset> createEmpty(Js5& animsArchive, Js5& basesArchive, int id, Bases* shared, const Ref<RecentFrames>& recent = nullptr);
    bool has(int number) const { return number >= packed_.length() || packed_[number].length == 0 || packed_[number].start >= 0; }  // or there is none
    void keep(Js5& animsArchive, const std::vector<int>& numbers);
    explicit AnimFrameset(const Ref<AnimFrame>& only);

    int length() const { return packed_.length(); }
    Ref<AnimFrame> frame(int number) const;  // may be null

private:
    struct Packed {
        int start = 0;  // -1: isn't kept
        uint16_t length = 0;  // 0: there is none
        uint16_t base = 0;    // in bases_
    };
    struct Unpacked {
        int number = -1;
        Ref<AnimFrame> frame;
    };
    UniqueArray<Packed> packed_;
    int id_ = -1;
    UniqueArray<int8_t> bytes_;
    std::vector<Ref<AnimBase>> bases_;
    Ref<RecentFrames> recent_;  // or null
    int recentSet_ = 0;         // its number there
    mutable Unpacked last_, before_;  // the two that were asked for last

    AnimFrameset() {}
};

} // namespace rt4

#endif
