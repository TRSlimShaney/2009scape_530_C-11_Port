#ifndef RT4_ANIMATION_H
#define RT4_ANIMATION_H

#include "config/SeqType.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class BasType;
class Model;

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

// What a body does
struct BodyPose {
    static const int PARTS = 12;

    AnimationFrame action, movement;
    const Animation* parts = nullptr;  // animations of some parts only, PARTS of them; may be missing
    bool isFar = false;         // nor this: a simpler model is enough (SimpleModel)
    bool waitsForRoom = false;  // not in the original: there may be no model yet for lack of memory (MemoryMeter)
};

// A copy of the model in that pose, or null if nothing moves. bas (or null) tells how its parts were placed.
// With GlobalConfig::keepsMistakes it throws CannotDraw where the original fails: when a part is animated but
// bas places none, and then for everyone that moves (of those with the same hasFailed) until one with placed
// parts was drawn.
Ref<Model> animateBody(Client& client, const Ref<Model>& model, const BodyPose& pose, const BasType* bas, bool& hasFailed);

} // namespace rt4

#endif
