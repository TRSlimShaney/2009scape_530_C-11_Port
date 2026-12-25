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

bool SeqType::applyTweening;
bool SeqType::neverTween = false;

void SeqType::setTweening(int tweening) {
    applyTweening = tweening == ALL;
    neverTween = tweening == OFF;
}

int SeqType::tweening() { return applyTweening ? ALL : neverTween ? OFF : GAME; }

SeqType::SeqType() = default;
SeqType::~SeqType() = default;

Ref<Model> SeqType::animateLocSoftware(int frame, int nextFrame, Ref<Model> model, int locInfo, int tweenDelta) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForLoc(true, true, true);
    }
    int rotation = locInfo & 0x3;
    Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && frames.length() > nextFrame) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = model->copyForLoc(!animFrameset->isAlphaTransformed(frameIdx), !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms);
    } else {
        copy = model->copyForLoc((!animFrameset->isAlphaTransformed(frameIdx)) & !nextAnimFrameset->isAlphaTransformed(nextFrame), (!animFrameset->isColorTransformed(frameIdx)) & !nextAnimFrameset->isColorTransformed(nextFrame), !hasModelTransforms);
    }
    if (GlRenderer::enabled && hasModelTransforms) {
        if (rotation == 1) {
            (castRef<GlModel>(copy))->rotateClockwiseAll();
        } else if (rotation == 2) {
            (castRef<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (castRef<GlModel>(copy))->rotateCounterClockwiseAll();
        }
    } else if (rotation == 1) {
        copy->rotateClockwise();
    } else if (rotation == 2) {
        copy->rotate180();
    } else if (rotation == 3) {
        copy->rotateCounterClockwise();
    }
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    if (GlRenderer::enabled && hasModelTransforms) {
        if (rotation == 1) {
            (castRef<GlModel>(copy))->rotateCounterClockwiseAll();
        } else if (rotation == 2) {
            (castRef<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (castRef<GlModel>(copy))->rotateClockwiseAll();
        }
    } else if (rotation == 1) {
        copy->rotateCounterClockwise();
    } else if (rotation == 2) {
        copy->rotate180();
    } else if (rotation == 3) {
        copy->rotateClockwise();
    }
    return copy;
}

Ref<Model> SeqType::animateEntity(Ref<Model> model, int nextFrame, int tweenDelta, int frame) {
    int frameId = frames[frame];
    int delay = frameDelay[frame];
    Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && nextFrame < frames.length()) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    Ref<AnimFrameset> secondaryFrameset = nullptr;
    Ref<AnimFrameset> secondaryNextFrameset = nullptr;
    int secondaryFrameIdx = 0;
    int secondaryNextFrameIdx = 0;
    if (frameset != nullptr) {
        if (frameset.length() > frame) {
            secondaryFrameIdx = frameset[frame];
            if (secondaryFrameIdx != 65535) {
                secondaryFrameset = SeqTypeList::getAnimFrameset(secondaryFrameIdx >> 16);
                secondaryFrameIdx &= 0xFFFF;
            }
        }
        if (tweens() && nextFrame != -1 && frameset.length() > nextFrame) {
            secondaryNextFrameIdx = frameset[nextFrame];
            if (secondaryNextFrameIdx != 65535) {
                secondaryNextFrameset = SeqTypeList::getAnimFrameset(secondaryNextFrameIdx >> 16);
                secondaryNextFrameIdx &= 0xFFFF;
            }
        }
    }
    bool noAlpha = !animFrameset->isAlphaTransformed(frameIdx);
    bool noColor = !animFrameset->isColorTransformed(frameIdx);
    if (secondaryFrameset != nullptr) {
        noAlpha &= !secondaryFrameset->isAlphaTransformed(secondaryFrameIdx);
        noColor &= !secondaryFrameset->isColorTransformed(secondaryFrameIdx);
    }
    if (nextAnimFrameset != nullptr) {
        noAlpha &= !nextAnimFrameset->isAlphaTransformed(nextFrame);
        noColor &= !nextAnimFrameset->isColorTransformed(nextFrame);
    }
    if (secondaryNextFrameset != nullptr) {
        noAlpha &= !secondaryNextFrameset->isAlphaTransformed(secondaryNextFrameIdx);
        noColor &= !secondaryNextFrameset->isColorTransformed(secondaryNextFrameIdx);
    }
    Ref<Model> copy = model->copyForEntity(noAlpha, noColor, !hasModelTransforms);
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    if (secondaryFrameset != nullptr) {
        copy->applyAnimation(secondaryFrameset, secondaryFrameIdx, secondaryNextFrameset, secondaryNextFrameIdx, tweenDelta - 1, delay, hasModelTransforms);
    }
    return copy;
}

Ref<Model> SeqType::animateLocGl(int nextFrame, int frame, int tweenDelta, int locInfo, Ref<Model> model) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    int rotation = locInfo & 0x3;
    Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && nextFrame < frames.length()) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = model->copyForEntity(!animFrameset->isAlphaTransformed(frameIdx), !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms);
    } else {
        copy = model->copyForEntity((!animFrameset->isAlphaTransformed(frameIdx)) & !nextAnimFrameset->isAlphaTransformed(nextFrame), (!animFrameset->isColorTransformed(frameIdx)) & !nextAnimFrameset->isColorTransformed(nextFrame), !hasModelTransforms);
    }
    if (hasModelTransforms && GlRenderer::enabled) {
        if (rotation == 1) {
            (castRef<GlModel>(copy))->rotateClockwiseAll();
        } else if (rotation == 2) {
            (castRef<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (castRef<GlModel>(copy))->rotateCounterClockwiseAll();
        }
    } else if (rotation == 1) {
        copy->rotateClockwise();
    } else if (rotation == 2) {
        copy->rotate180();
    } else if (rotation == 3) {
        copy->rotateCounterClockwise();
    }
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    if (hasModelTransforms && GlRenderer::enabled) {
        if (rotation == 1) {
            (castRef<GlModel>(copy))->rotateCounterClockwiseAll();
        } else if (rotation == 2) {
            (castRef<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (castRef<GlModel>(copy))->rotateClockwiseAll();
        }
    } else if (rotation == 1) {
        copy->rotateCounterClockwise();
    } else if (rotation == 2) {
        copy->rotate180();
    } else if (rotation == 3) {
        copy->rotateClockwise();
    }
    return copy;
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

Ref<Model> SeqType::animateSpotAnim(int nextFrame, int tweenDelta, int frame, Ref<Model> model) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForAnimation(true, true, true);
    }
    Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && frames.length() > nextFrame) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = model->copyForAnimation(!animFrameset->isAlphaTransformed(frameIdx), !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms);
    } else {
        copy = model->copyForAnimation((!animFrameset->isAlphaTransformed(frameIdx)) & !nextAnimFrameset->isAlphaTransformed(nextFrame), (!animFrameset->isColorTransformed(frameIdx)) & !nextAnimFrameset->isColorTransformed(nextFrame), !hasModelTransforms);
    }
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    return copy;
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

void SeqType::clinit() {
    applyTweening = GlobalConfig::USE_TWEENING;
}

} // namespace rt4
