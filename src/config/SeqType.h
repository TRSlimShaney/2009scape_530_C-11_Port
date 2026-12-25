#ifndef RT4_SEQTYPE_H
#define RT4_SEQTYPE_H

#include "jvm/jvm.h"
#include "config/ConfigType.h"

namespace rt4 {

class Buffer;
class Model;

class SeqType : public ConfigType {
public:
    // Not in Java, which has applyTweening alone (on: every animation): GAME leaves the ones the cache marks,
    // OFF none.
    enum Tweening { ALL, GAME, OFF };
    static void setTweening(int tweening);
    static int tweening();
    static bool neverTween;
    bool tweens() const { return applyTweening || (tween && !neverTween); }

    static bool applyTweening;
    JArray<int> frames;
    JArray<bool> framegroup;
    JArray<JArray<int>> soundeffect;
    JArray<int> frameDelay;
    JArray<int> frameset;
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

    SeqType();
    virtual ~SeqType();

    Ref<Model> animateLocSoftware(int frame, int nextFrame, Ref<Model> model, int locInfo, int tweenDelta);
    Ref<Model> animateEntity(Ref<Model> model, int nextFrame, int tweenDelta, int frame);
    Ref<Model> animateLocGl(int nextFrame, int frame, int tweenDelta, int locInfo, Ref<Model> model);
    void postDecode() override;
    Ref<Model> animateSpotAnim(int nextFrame, int tweenDelta, int frame, Ref<Model> model);

    static void clinit();

protected:
    void decodeField(int field, Buffer& buffer) override;
};

} // namespace rt4

#endif
