// Not in the original: what to move to smoothly where the numbers of the next frame would lead the wrong way.
//
// Over the end of a loop: sails that look the same every quarter turn have an
// animation of a quarter turn: from its last frame they'd be turned all the way back to the first.
#ifndef RT4_ANIMLOOP_H
#define RT4_ANIMLOOP_H

#include <vector>

#include "core/Object.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

// What to move to from the last of these frames, which repeat, in place of the first: what turns or slides one way
// all along goes on by its usual step. The only frame of a frameset; null when the first is right.
Ref<AnimFrameset> continueLoop(const std::vector<Ref<AnimFrame>>& loop);

// Three angles, about z, then x, then y, can be written in two ways: with the x mirrored and the others half a turn
// on. Makes "to" the one closer to "from"; between the others an arm would go all the way around.
void takeNearerAngles(const int (&from)[3], int (&to)[3]);

} // namespace rt4

#endif
