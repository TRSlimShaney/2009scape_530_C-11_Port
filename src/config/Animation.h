#ifndef RT4_ANIMATION_H
#define RT4_ANIMATION_H

#include "config/SeqType.h"
#include "core/Object.h"
#include "graphics/Model.h"

namespace rt4 {

class Client;
class BasType;

// A moment in an animation
struct AnimationFrame {
    Ref<SeqType> seq;  // null if there is no animation
    int frame = 0;
    int nextFrame = -1;  // to move smoothly to, or -1
    int time = 0;        // since the frame began

    AnimationFrame() {}
    AnimationFrame(const Ref<SeqType>& seq, int frame, int nextFrame, int time) : seq(seq), frame(frame), nextFrame(nextFrame), time(time) {}
};

// An animation that is going on
struct Animation {
    int id = -1;  // of its SeqType, or -1 for none
    int frame = 0, nextFrame = -1, time = 0;
    int delay = 0;    // before it starts
    int replays = 0;  // done

    void start(int seq, int newDelay);
    AnimationFrame now(Client& client) const;

    // Goes on for one cycle, and stops (id is -1) after the last time. sound(frame) is called for each new frame.
    template <typename Sound>
    void advance(const SeqType& seq, Sound sound) {
        const int count = seq.frames.length();
        time++;
        if (frame < count && time > seq.frameDelay[frame]) {
            time = 1;
            frame++;
            sound(frame);
        }
        if (frame >= count) {
            frame -= seq.replayoff;
            replays++;
            if (replays >= seq.replaycount || frame < 0 || frame >= count) id = -1;
            else sound(frame);
        }
        nextFrame = frame + 1;
        if (nextFrame >= count) {
            nextFrame -= seq.replayoff;
            if (replays + 1 >= seq.replaycount || nextFrame < 0 || nextFrame >= count) nextFrame = -1;
        }
    }
};

// Not in the original: in a crowd on a PlayStation 2, those who aren't near take turns (PoseTurns). Every other picture shows them
// as in the one before, in their new place.
struct KeptPose {
    Ref<Model> of;  // the model that was moved; null if there is nothing to show again
    Mesh::Kept model;
    int picture = 0;   // that it was made for
    int turn = -1;     // in even pictures or odd ones
};

// What a body does
struct BodyPose {
    static const int PARTS = 12;

    AnimationFrame action, movement;
    const Animation* parts = nullptr;  // animations of some parts only, PARTS of them; may be missing
    bool waitsForRoom = false;  // not in the original: there may be no model yet for lack of memory (MemoryMeter)
    bool isFar = false;         // nor this: a simpler model is enough (SimpleModel)
    KeptPose* kept = nullptr;   // nor these. Null if it doesn't take turns
    bool showsKept = false;     // it isn't its turn
};

// A copy of the model in that pose, or null if nothing moves. bas (or null) tells how its parts were placed.
// With GlobalConfig::keepsMistakes it throws CannotDraw where the original fails: when a part is animated but
// bas places none, and then for everyone that moves (of those with the same hasFailed) until one with placed
// parts was drawn.
Ref<Model> animateBody(Client& client, const Ref<Model>& model, const BodyPose& pose, const BasType* bas, bool& hasFailed);

} // namespace rt4

#endif
