#include "config/SeqType.h"

#include "config/GlobalConfig.h"
#include "config/SeqTypeList.h"
#include "core/Buffer.h"
#include "graphics/AnimFrameset.h"
#include "graphics/GlModel.h"
#include "graphics/GlRenderer.h"
#include "graphics/Model.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

bool SeqType::applyTweening = GlobalConfig::USE_TWEENING;
bool SeqType::neverTween = false;

void SeqType::setTweening(int tweening) {
    applyTweening = tweening == ALL;
    neverTween = tweening == OFF;
}

int SeqType::tweening() { return applyTweening ? ALL : neverTween ? OFF : GAME; }

SeqType::SeqType() = default;
SeqType::~SeqType() = default;

namespace {

typedef Ref<Model> (Model::*Copy)(bool shareAlpha, bool shareColors, bool shareNormals);

// A frame, by a number that has its frameset, too
struct FrameId {
    Ref<AnimFrameset> frameset;
    int frame = 0;

    FrameId() {}
    explicit FrameId(int id) : frameset(SeqTypeList::getAnimFrameset(id >> 16)), frame(id & 0xFFFF) {}
    bool changesAlpha() const { return frameset != nullptr && frameset->frames[frame]->changesAlpha; }
    bool changesColors() const { return frameset != nullptr && frameset->frames[frame]->changesColors; }
};

// An entity can have a second set of frames, which moves other parts of it.
Ref<Model> animate(const SeqType& seq, const Ref<Model>& model, Copy copy, int frame, int nextFrame, int time, int quarters, bool usesSecondSet) {
    const FrameId now(seq.frames[frame]);
    if (now.frameset == nullptr) return (model.get()->*copy)(true, true, true);
    FrameId next, secondNow, secondNext;
    if (seq.tweens() && nextFrame != -1 && nextFrame < seq.frames.length()) {
        next = FrameId(seq.frames[nextFrame]);
        nextFrame = next.frame;  // in the original this is then the number for the second set, too
    }
    if (usesSecondSet && seq.frameset != nullptr) {
        const auto second = [&seq](int i) { return i < seq.frameset.length() && seq.frameset[i] != 65535 ? FrameId(seq.frameset[i]) : FrameId(); };
        secondNow = second(frame);
        if (seq.tweens() && nextFrame != -1) secondNext = second(nextFrame);
    }
    bool changesAlpha = false, changesColors = false;
    for (const FrameId& id : {now, next, secondNow, secondNext}) {
        changesAlpha |= id.changesAlpha();
        changesColors |= id.changesColors();
    }
    const bool turnNormals = seq.hasModelTransforms;
    const int duration = seq.frameDelay[frame];
    const Ref<Model> moved = (model.get()->*copy)(!changesAlpha, !changesColors, !turnNormals);
    if (quarters != 0) moved->turnQuarters(quarters, turnNormals);
    moved->applyAnimation(now.frameset, now.frame, next.frameset, next.frame, time - 1, duration, turnNormals);
    if (secondNow.frameset != nullptr) moved->applyAnimation(secondNow.frameset, secondNow.frame, secondNext.frameset, secondNext.frame, time - 1, duration, turnNormals);
    if (quarters != 0) moved->turnQuarters(-quarters & 3, turnNormals);
    return moved;
}

} // namespace

Ref<Model> SeqType::animateLoc(const Ref<Model>& model, int frame, int nextFrame, int time, int quarters) const {
    return animate(*this, model, GlRenderer::enabled ? &Model::copyForEntity : &Model::copyForLoc, frame, nextFrame, time, quarters & 3, false);
}

Ref<Model> SeqType::animateEntity(const Ref<Model>& model, int frame, int nextFrame, int time) const {
    return animate(*this, model, &Model::copyForEntity, frame, nextFrame, time, 0, true);
}

Ref<Model> SeqType::animateSpotAnim(const Ref<Model>& model, int frame, int nextFrame, int time) const {
    return animate(*this, model, &Model::copyForAnimation, frame, nextFrame, time, 0, false);
}

void SeqType::postDecode() {
    if (looptype == -1) {
        if (framegroup == nullptr) {
            looptype = 0;
        } else {
            looptype = 2;
        }
    }
    if (movetype == -1) {
        if (framegroup == nullptr) {
            movetype = 0;
        } else {
            movetype = 2;
        }
    }
}

void SeqType::decodeField(int field, Buffer& buffer) {
    int count = 0;
    int i = 0;
    if (field == 1) {
        count = buffer.g2();
        frameDelay = Array<int>(count);
        for (i = 0; i < count; i++) {
            frameDelay[i] = buffer.g2();
        }
        frames = Array<int>(count);
        for (i = 0; i < count; i++) {
            frames[i] = buffer.g2();
        }
        for (i = 0; i < count; i++) {
            frames[i] += buffer.g2() << 16;
        }
    } else if (field == 2) {
        replayoff = buffer.g2();
    } else if (field == 3) {
        framegroup = Array<bool>(256);
        count = buffer.g1();
        for (i = 0; i < count; i++) {
            framegroup[buffer.g1()] = true;
        }
    } else if (field == 4) {
        stretches = true;
    } else if (field == 5) {
        priority = buffer.g1();
    } else if (field == 6) {
        mainhand = buffer.g2();
    } else if (field == 7) {
        offhand = buffer.g2();
    } else if (field == 8) {
        replaycount = buffer.g1();
    } else if (field == 9) {
        looptype = buffer.g1();
    } else if (field == 10) {
        movetype = buffer.g1();
    } else if (field == 11) {
        exactmove = buffer.g1();
    } else if (field == 12) {
        count = buffer.g1();
        frameset = Array<int>(count);
        for (i = 0; i < count; i++) {
            frameset[i] = buffer.g2();
        }
        for (i = 0; i < count; i++) {
            frameset[i] += buffer.g2() << 16;
        }
    } else if (field == 13) {
        count = buffer.g2();
        soundeffect = Array<Array<int>>(count);
        for (i = 0; i < count; i++) {
            int soundCount = buffer.g1();
            if (soundCount > 0) {
                soundeffect[i] = Array<int>(soundCount);
                soundeffect[i][0] = buffer.g3();
                for (int j = 1; j < soundCount; j++) {
                    soundeffect[i][j] = buffer.g2();
                }
            }
        }
    } else if (field == 14) {
        hasModelTransforms = true;
    } else if (field == 15) {
        tween = true;
    } else if (field == 16) {
        updateShadows = true;
    }
}

} // namespace rt4
