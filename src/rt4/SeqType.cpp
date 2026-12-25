#include "rt4/SeqType.h"

#include "rt4/AnimFrameset.h"
#include "rt4/Buffer.h"
#include "rt4/GlModel.h"
#include "rt4/GlRenderer.h"
#include "rt4/GlobalConfig.h"
#include "rt4/Model.h"
#include "rt4/SeqTypeList.h"
#include "rt4/gen/JavaExternals.h"

namespace rt4 {

using jvm::JArray;
using jvm::Ref;
using jvm::jnew;

bool SeqType::applyTweening;
bool SeqType::neverTween = false;

void SeqType::setTweening(int tweening) {
    applyTweening = tweening == ALL;
    neverTween = tweening == OFF;
}

int SeqType::tweening() { return applyTweening ? ALL : neverTween ? OFF : GAME; }

SeqType::SeqType() {
}

SeqType::~SeqType() {
}

void SeqType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        int opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        decode(opcode, buffer);
    }
}

jvm::Ref<Model> SeqType::animateLocSoftware(int frame, int nextFrame, jvm::Ref<Model> model, int locInfo, int tweenDelta) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForLoc(true, true, true);
    }
    int rotation = locInfo & 0x3;
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && frames.length() > nextFrame) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { bool seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForLoc(seq1, !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { bool seq4 = [&]() -> bool { bool seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForLoc(seq4, [&]() -> bool { bool seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !hasModelTransforms); }();
    }
    if (GlRenderer::enabled && hasModelTransforms) {
        if (rotation == 1) {
            (jvm::jcast<GlModel>(copy))->rotateClockwiseAll();
        } else if (rotation == 2) {
            (jvm::jcast<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (jvm::jcast<GlModel>(copy))->rotateCounterClockwiseAll();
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
            (jvm::jcast<GlModel>(copy))->rotateCounterClockwiseAll();
        } else if (rotation == 2) {
            (jvm::jcast<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (jvm::jcast<GlModel>(copy))->rotateClockwiseAll();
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

jvm::Ref<Model> SeqType::animateEntity(jvm::Ref<Model> model, int nextFrame, int tweenDelta, int frame) {
    int frameId = frames[frame];
    int delay = frameDelay[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && nextFrame < frames.length()) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<AnimFrameset> secondaryFrameset = nullptr;
    jvm::Ref<AnimFrameset> secondaryNextFrameset = nullptr;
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
    jvm::Ref<Model> copy = model->copyForEntity(noAlpha, noColor, !hasModelTransforms);
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    if (secondaryFrameset != nullptr) {
        copy->applyAnimation(secondaryFrameset, secondaryFrameIdx, secondaryNextFrameset, secondaryNextFrameIdx, tweenDelta - 1, delay, hasModelTransforms);
    }
    return copy;
}

jvm::Ref<Model> SeqType::animateLocGl(int nextFrame, int frame, int tweenDelta, int locInfo, jvm::Ref<Model> model) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    int rotation = locInfo & 0x3;
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && nextFrame < frames.length()) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { bool seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForEntity(seq1, !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { bool seq4 = [&]() -> bool { bool seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForEntity(seq4, [&]() -> bool { bool seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !hasModelTransforms); }();
    }
    if (hasModelTransforms && GlRenderer::enabled) {
        if (rotation == 1) {
            (jvm::jcast<GlModel>(copy))->rotateClockwiseAll();
        } else if (rotation == 2) {
            (jvm::jcast<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (jvm::jcast<GlModel>(copy))->rotateCounterClockwiseAll();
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
            (jvm::jcast<GlModel>(copy))->rotateCounterClockwiseAll();
        } else if (rotation == 2) {
            (jvm::jcast<GlModel>(copy))->rotate180All();
        } else if (rotation == 3) {
            (jvm::jcast<GlModel>(copy))->rotateClockwiseAll();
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

jvm::Ref<Model> SeqType::animateSpotAnim(int nextFrame, int tweenDelta, int frame, jvm::Ref<Model> model) {
    int delay = frameDelay[frame];
    int frameId = frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    int frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForAnimation(true, true, true);
    }
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (tweens() && nextFrame != -1 && frames.length() > nextFrame) {
        int nextFrameId = frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { bool seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForAnimation(seq1, !animFrameset->isColorTransformed(frameIdx), !hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { bool seq4 = [&]() -> bool { bool seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForAnimation(seq4, [&]() -> bool { bool seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !hasModelTransforms); }();
    }
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, hasModelTransforms);
    return copy;
}

void SeqType::decode(int opcode, jvm::Ref<Buffer> buffer) {
    int count = 0;
    int i = 0;
    if (opcode == 1) {
        count = buffer->g2();
        frameDelay = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            frameDelay[i] = buffer->g2();
        }
        frames = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            frames[i] = buffer->g2();
        }
        for (i = 0; i < count; i++) {
            frames[i] += buffer->g2() << 16;
        }
    } else if (opcode == 2) {
        replayoff = buffer->g2();
    } else if (opcode == 3) {
        framegroup = jvm::JArray<bool>(256);
        count = buffer->g1();
        for (i = 0; i < count; i++) {
            framegroup[buffer->g1()] = true;
        }
    } else if (opcode == 4) {
        stretches = true;
    } else if (opcode == 5) {
        priority = buffer->g1();
    } else if (opcode == 6) {
        mainhand = buffer->g2();
    } else if (opcode == 7) {
        offhand = buffer->g2();
    } else if (opcode == 8) {
        replaycount = buffer->g1();
    } else if (opcode == 9) {
        looptype = buffer->g1();
    } else if (opcode == 10) {
        movetype = buffer->g1();
    } else if (opcode == 11) {
        exactmove = buffer->g1();
    } else if (opcode == 12) {
        count = buffer->g1();
        frameset = jvm::JArray<int>(count);
        for (i = 0; i < count; i++) {
            frameset[i] = buffer->g2();
        }
        for (i = 0; i < count; i++) {
            frameset[i] += buffer->g2() << 16;
        }
    } else if (opcode == 13) {
        count = buffer->g2();
        soundeffect = jvm::JArray<jvm::JArray<int> >(count);
        for (i = 0; i < count; i++) {
            int soundCount = buffer->g1();
            if (soundCount > 0) {
                soundeffect[i] = jvm::JArray<int>(soundCount);
                soundeffect[i][0] = buffer->g3();
                for (int j = 1; j < soundCount; j++) {
                    soundeffect[i][j] = buffer->g2();
                }
            }
        }
    } else if (opcode == 14) {
        hasModelTransforms = true;
    } else if (opcode == 15) {
        tween = true;
    } else if (opcode == 16) {
        updateShadows = true;
    }
}

// static initializers, in Java's textual order
void SeqType::clinit() {
    applyTweening = GlobalConfig::USE_TWEENING;
}

} // namespace rt4
