#ifndef RT4_SEQTYPE_H
#define RT4_SEQTYPE_H

#include "config/ConfigType.h"
#include "core/UniqueArray.h"
#include "graphics/AnimFrameset.h"

namespace rt4 {

class Buffer;
class Model;

class SeqType : public ConfigType {
public:
    // Not in the original, which has applyTweening alone (on: every animation): GAME leaves the ones the cache marks,
    // OFF none.
    enum Tweening { ALL, GAME, OFF };
    static void setTweening(int tweening);
    static int tweening();
    static bool neverTween;
    bool tweens() const { return applyTweening || (tween && !neverTween); }

    static bool applyTweening;
    UniqueArray<int> frames;
    UniqueArray<bool> framegroup;
    UniqueArray<UniqueArray<int>> soundeffect;
    UniqueArray<int> frameDelay;
    UniqueArray<int> frameset;
    int exactmove = 2;
    bool tween = false;
    int movetype = -1;
    int offhand = -1;
    bool hasModelTransforms = false;
    int replaycount = 99;
    int replayoff = -1;
    int looptype = -1;
    int priority = 5;
    bool stretches = false;
    int mainhand = -1;
    bool updateShadows = false;

    // A copy of the model, moved. nextFrame: to move smoothly to, or -1. time: since the frame began.
    // Each of these uses the memory of its last copy again.
    Ref<Model> animateLoc(const Ref<Model>& model, int frame, int nextFrame, int time, int quarters) const;  // it was turned this much
    Ref<Model> animateEntity(const Ref<Model>& model, int frame, int nextFrame, int time) const;
    Ref<Model> animateSpotAnim(const Ref<Model>& model, int frame, int nextFrame, int time) const;
    void postDecode() override;

protected:
    void decodeField(int field, Buffer& buffer) override;

private:
    // Not in the original: what to move to from the last frame when it repeats (graphics/AnimLoop.h). Null for the
    // first of the repeat, as the original does.
    Ref<AnimFrameset> afterLoop(const AnimBase* base) const;
    mutable Ref<AnimFrameset> afterLoop_;
    mutable const AnimBase* afterLoopOf_ = nullptr;  // for which it was made: they are loaded again at times
};

} // namespace rt4

#endif
