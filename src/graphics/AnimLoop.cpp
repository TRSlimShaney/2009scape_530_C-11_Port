// See AnimLoop.h.
#include "graphics/AnimLoop.h"

#include <algorithm>
#include <cstdint>
#include <cstdlib>

#include "core/Array.h"

namespace rt4 {

namespace {

typedef AnimFrame::Move Move;

int16_t Move::* const AXES[] = {&Move::x, &Move::y, &Move::z};
const size_t FEWEST = 4;    // frames, to tell a steady movement by
const int MOST_UNEVEN = 4;  // times the shortest step

const Move* find(const AnimFrame& frame, int group) {
    for (const Move& move : frame.moves)
        if (move.group == group) return &move;
    return nullptr;
}

int difference(int from, int to, bool isAngle) {
    if (!isAngle) return to - from;
    const int turn = (to - from) & 2047;
    return turn >= 1024 ? turn - 2048 : turn;
}

// Whether something can look the same after this turn: a half, a third, a quarter, a sixth or an eighth
bool isSymmetry(int turn) {
    for (int parts : {2, 3, 4, 6, 8})
        if (std::abs(std::abs(turn) - 2048 / parts) <= 2) return true;
    return false;
}

// Where values that all go one way are to go after the last, if the first is a way back. False if it isn't.
bool goesOn(const std::vector<int>& values, bool isAngle, int& next) {
    int sum = 0, least = 0, most = 0;
    for (size_t i = 1; i < values.size(); i++) {
        const int step = difference(values[i - 1], values[i], isAngle);
        if (step == 0 || (sum != 0 && (step > 0) != (sum > 0))) return false;
        sum += step;
        least = i == 1 ? std::abs(step) : std::min(least, std::abs(step));
        most = std::max(most, std::abs(step));
    }
    const int back = difference(values.back(), values.front(), isAngle);
    const int usual = sum / ((int)values.size() - 1);
    // nearly there already: the last frame is the first again
    if (most > least * MOST_UNEVEN || (back > 0) == (sum > 0) || std::abs(back) < 2 * std::abs(usual)) return false;
    next = values.back() + (isAngle && isSymmetry(sum) ? 0 : usual);
    return true;
}

} // namespace

void takeNearerAngles(const int (&from)[3], int (&to)[3]) {
    const int other[3] = {(1024 - to[0]) & 2047, (to[1] + 1024) & 2047, (to[2] + 1024) & 2047};
    int way = 0, otherWay = 0;
    for (int i = 0; i < 3; i++) {
        way += std::abs(difference(from[i], to[i], true));
        otherWay += std::abs(difference(from[i], other[i], true));
    }
    if (otherWay < way) std::copy(other, other + 3, to);
}

Ref<AnimFrameset> continueLoop(const std::vector<Ref<AnimFrame>>& loop) {
    if (loop.size() < FEWEST) return nullptr;
    const Ref<AnimBase>& base = loop[0]->base;
    for (const Ref<AnimFrame>& frame : loop)
        if (frame->base->id != base->id) return nullptr;
    Ref<AnimFrame> next;
    for (int group = 0; group < base->groups.length(); group++) {
        const int type = base->groups[group].type;
        if (type != transformation::ROTATE && type != transformation::MOVE) continue;
        for (const auto axis : AXES) {
            std::vector<int> values;
            for (const Ref<AnimFrame>& frame : loop) {
                const Move* const move = find(*frame, group);
                values.push_back(move == nullptr ? 0 : move->*axis);
            }
            int value;
            if (!goesOn(values, type == transformation::ROTATE, value)) continue;
            if (next == nullptr) next = makeRef<AnimFrame>(*loop[0]);
            auto at = std::find_if(next->moves.begin(), next->moves.end(), [group](const Move& move) { return move.group >= group; });
            if (at == next->moves.end() || at->group != group) at = next->moves.insert(at, Move{(int16_t)group, 0, 0, 0, -1, 0});
            (*at).*axis = (int16_t)value;
        }
    }
    if (next == nullptr) return nullptr;
    const Ref<AnimFrameset> frameset = makeRef<AnimFrameset>();
    frameset->frames = UniqueArray<Ref<AnimFrame>>(1);
    frameset->frames[0] = next;
    return frameset;
}

} // namespace rt4
