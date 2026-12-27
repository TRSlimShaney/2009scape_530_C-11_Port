#include "config/SeqType.h"

#include "client/Client.h"
#include <vector>

#include "config/GlobalConfig.h"
#include "config/SeqTypeList.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "graphics/AnimFrameset.h"
#include "graphics/AnimLoop.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"

namespace rt4 {

bool SeqType::applyTweening = GlobalConfig::USE_TWEENING;
bool SeqType::neverTween = false;

void SeqType::setTweening(int tweening) {
    applyTweening = tweening == ALL;
    neverTween = tweening == OFF;
}

int SeqType::tweening() { return applyTweening ? ALL : neverTween ? OFF : GAME; }

namespace {

typedef Ref<Model> (Model::*Copy)(bool shareAlpha, bool shareColors, bool shareNormals);

// A frame, by a number that has its frameset, too
struct FrameId {
    Ref<AnimFrameset> frameset;
    int frame = 0;

    FrameId() {}
    explicit FrameId(int id) : frameset(theClient().seqTypes.getAnimFrameset(id >> 16)), frame(id & 0xFFFF) {}
    bool changesAlpha() const { return frameset != nullptr && frameset->frames[frame]->changesAlpha; }
    bool changesColors() const { return frameset != nullptr && frameset->frames[frame]->changesColors; }
};

// An entity can have a second set of frames, which moves other parts of it.
Ref<Model> animate(const SeqType& seq, const Ref<Model>& model, Copy copy, int frame, int nextFrame, int time, int quarters, bool usesSecondSet, const Ref<AnimFrameset>& afterLoop = nullptr) {
    const FrameId now(seq.frames[frame]);
    if (now.frameset == nullptr) return (model.get()->*copy)(true, true, true);
    FrameId next, secondNow, secondNext;
    if (seq.tweens() && nextFrame != -1 && nextFrame < seq.frames.length()) {
        next = FrameId(seq.frames[nextFrame]);
        nextFrame = next.frame;  // in the original this is then the number for the second set, too
    }
    if (afterLoop != nullptr && next.frameset != nullptr) {
        next.frameset = afterLoop;
        next.frame = 0;
    }
    if (usesSecondSet && !seq.frameset.empty()) {
        const auto second = [&seq](int i) { return i < seq.frameset.length() && seq.frameset.at(i) != 65535 ? FrameId(seq.frameset.at(i)) : FrameId(); };
        secondNow = second(frame);
        if (seq.tweens() && nextFrame != -1) secondNext = second(nextFrame);
    }
    bool changesAlpha = false, changesColors = false;
    for (const FrameId& id : {now, next, secondNow, secondNext}) {
        changesAlpha |= id.changesAlpha();
        changesColors |= id.changesColors();
    }
    const bool turnNormals = seq.hasModelTransforms;
    const int duration = seq.frameDelay.at(frame);
    const Ref<Model> moved = (model.get()->*copy)(!changesAlpha, !changesColors, !turnNormals);
    if (quarters != 0) moved->turnQuarters(quarters, turnNormals);
    moved->applyAnimation(now.frameset, now.frame, next.frameset, next.frame, time - 1, duration, turnNormals);
    if (secondNow.frameset != nullptr) moved->applyAnimation(secondNow.frameset, secondNow.frame, secondNext.frameset, secondNext.frame, time - 1, duration, turnNormals);
    if (quarters != 0) moved->turnQuarters(-quarters & 3, turnNormals);
    return moved;
}

} // namespace

Ref<Model> SeqType::animateLoc(const Ref<Model>& model, int frame, int nextFrame, int time, int quarters) const {
    Ref<AnimFrameset> next;
    if (tweens() && !theClient().config.keepsMistakes && frame == frames.length() - 1 && nextFrame == frames.length() - replayoff) {
        const FrameId now(frames[frame]);
        if (now.frameset != nullptr) next = afterLoop(now.frameset->frames[now.frame]->base.get());
    }
    return animate(*this, model, theClient().gl.enabled ? &Model::copyForEntity : &Model::copyForLoc, frame, nextFrame, time, quarters & 3, false, next);
}

Ref<AnimFrameset> SeqType::afterLoop(const AnimBase* base) const {
    if (afterLoopOf_ == base) return afterLoop_;
    std::vector<Ref<AnimFrame>> loop;
    for (int i = frames.length() - replayoff; i < frames.length(); i++) {
        const FrameId id(frames[i]);
        if (id.frameset == nullptr || id.frameset->frames[id.frame] == nullptr) return nullptr;  // not loaded yet
        loop.push_back(id.frameset->frames[id.frame]);
    }
    afterLoop_ = continueLoop(loop);
    afterLoopOf_ = base;
    return afterLoop_;
}

Ref<Model> SeqType::animateEntity(const Ref<Model>& model, int frame, int nextFrame, int time) const {
    return animate(*this, model, &Model::copyForEntity, frame, nextFrame, time, 0, true);
}

Ref<Model> SeqType::animateSpotAnim(const Ref<Model>& model, int frame, int nextFrame, int time) const {
    return animate(*this, model, &Model::copyForAnimation, frame, nextFrame, time, 0, false);
}

void SeqType::postDecode() {
    const int usual = framegroup.empty() ? 0 : 2;
    if (looptype == -1) looptype = usual;
    if (movetype == -1) movetype = usual;
}

void SeqType::decodeField(int field, Buffer& buffer) {
    // The lower halves of all the numbers, then the upper ones
    const auto readFrames = [&buffer](int count) -> UniqueArray<int> {
        UniqueArray<int> all = buffer.g2s(count);
        for (int& frame : all) frame += buffer.g2() << 16;
        return all;
    };
    switch (field) {
        case 1: {
            const int count = buffer.g2();
            frameDelay = buffer.g2s(count);
            frames = readFrames(count);
            break;
        }
        case 2: replayoff = buffer.g2(); break;
        case 3:
            framegroup = UniqueArray<bool>(256);
            for (int count = buffer.g1(); count > 0; count--) framegroup.at(buffer.g1()) = true;
            break;
        case 4: stretches = true; break;
        case 5: priority = buffer.g1(); break;
        case 6: mainhand = buffer.g2(); break;
        case 7: offhand = buffer.g2(); break;
        case 8: replaycount = buffer.g1(); break;
        case 9: looptype = buffer.g1(); break;
        case 10: movetype = buffer.g1(); break;
        case 11: exactmove = buffer.g1(); break;
        case 12: frameset = readFrames(buffer.g1()); break;
        case 13:
            soundeffect = UniqueArray<UniqueArray<int>>(buffer.g2());
            for (UniqueArray<int>& sounds : soundeffect) {
                const int count = buffer.g1();
                if (count == 0) continue;
                sounds = UniqueArray<int>(count);
                sounds[0] = buffer.g3();  // the others are used at random instead
                for (int i = 1; i < count; i++) sounds.at(i) = buffer.g2();
            }
            break;
        case 14: hasModelTransforms = true; break;
        case 15: tween = true; break;
        case 16: updateShadows = true; break;
    }
}

} // namespace rt4
