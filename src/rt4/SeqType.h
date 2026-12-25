#ifndef RT4_SEQTYPE_H
#define RT4_SEQTYPE_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Model;

class SeqType : public jvm::JObject {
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
    int id{};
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

    virtual void decode(Ref<Buffer> buffer);
    virtual Ref<Model> animateLocSoftware(int frame, int nextFrame, Ref<Model> model, int locInfo, int tweenDelta);
    virtual Ref<Model> animateEntity(Ref<Model> model, int nextFrame, int tweenDelta, int frame);
    virtual Ref<Model> animateLocGl(int nextFrame, int frame, int tweenDelta, int locInfo, Ref<Model> model);
    virtual void postDecode();
    virtual Ref<Model> animateSpotAnim(int nextFrame, int tweenDelta, int frame, Ref<Model> model);
    void decode(int opcode, Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
