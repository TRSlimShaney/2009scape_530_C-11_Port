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
    jvm::JArray<int> frames;
    jvm::JArray<bool> framegroup;
    int id{};
    jvm::JArray<jvm::JArray<int> > soundeffect;
    jvm::JArray<int> frameDelay;
    jvm::JArray<int> frameset;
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

    virtual void decode(jvm::Ref<Buffer> buffer);
    virtual jvm::Ref<Model> animateLocSoftware(int frame, int nextFrame, jvm::Ref<Model> model, int locInfo, int tweenDelta);
    virtual jvm::Ref<Model> animateEntity(jvm::Ref<Model> model, int nextFrame, int tweenDelta, int frame);
    virtual jvm::Ref<Model> animateLocGl(int nextFrame, int frame, int tweenDelta, int locInfo, jvm::Ref<Model> model);
    virtual void postDecode();
    virtual jvm::Ref<Model> animateSpotAnim(int nextFrame, int tweenDelta, int frame, jvm::Ref<Model> model);
    void decode(int opcode, jvm::Ref<Buffer> buffer);

    static void clinit();
};

} // namespace rt4

#endif
