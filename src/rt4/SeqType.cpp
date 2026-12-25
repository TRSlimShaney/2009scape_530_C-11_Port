// rt4/SeqType.java -> C++11. Translated by tools/java2cpp; review, then change this line to say Hand-ported.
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

// ---- SeqType ---------------------------------------------------------------

jboolean SeqType::applyTweening;
jboolean SeqType::neverTween = false;

void SeqType::setTweening(jint tweening) {
    applyTweening = tweening == ALL;
    neverTween = tweening == OFF;
}

jint SeqType::tweening() { return applyTweening ? ALL : neverTween ? OFF : GAME; }

SeqType::SeqType() {
}

SeqType::~SeqType() {
}

// client!tk.a (Lclient!wa;B)V
void SeqType::decode(jvm::Ref<Buffer> buffer) {
    while (true) {
        jint opcode = buffer->g1();
        if (opcode == 0) {
            return;
        }
        this->decode(opcode, buffer);
    }
}

// client!tk.a (IIILclient!ak;II)Lclient!ak;
jvm::Ref<Model> SeqType::animateLocSoftware(jint frame, jint nextFrame, jvm::Ref<Model> model, jint locInfo, jint tweenDelta) {
    jint delay = this->frameDelay[frame];
    jint frameId = this->frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    jint frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForLoc(true, true, true);
    }
    jint rotation = locInfo & 0x3;
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (this->tweens() && nextFrame != -1 && this->frames.length() > nextFrame) {
        jint nextFrameId = this->frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForLoc(seq1, !animFrameset->isColorTransformed(frameIdx), !this->hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq4 = [&]() -> jboolean { jboolean seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForLoc(seq4, [&]() -> jboolean { jboolean seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !this->hasModelTransforms); }();
    }
    if (GlRenderer::enabled && this->hasModelTransforms) {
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
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, this->hasModelTransforms);
    if (GlRenderer::enabled && this->hasModelTransforms) {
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

// client!tk.a (Lclient!ak;BIII)Lclient!ak;
jvm::Ref<Model> SeqType::animateEntity(jvm::Ref<Model> model, jint nextFrame, jint tweenDelta, jint frame) {
    jint frameId = this->frames[frame];
    jint delay = this->frameDelay[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    jint frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (this->tweens() && nextFrame != -1 && nextFrame < this->frames.length()) {
        jint nextFrameId = this->frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<AnimFrameset> secondaryFrameset = nullptr;
    jvm::Ref<AnimFrameset> secondaryNextFrameset = nullptr;
    jint secondaryFrameIdx = 0;
    jint secondaryNextFrameIdx = 0;
    if (this->frameset != nullptr) {
        if (this->frameset.length() > frame) {
            secondaryFrameIdx = this->frameset[frame];
            if (secondaryFrameIdx != 65535) {
                secondaryFrameset = SeqTypeList::getAnimFrameset(secondaryFrameIdx >> 16);
                secondaryFrameIdx &= 0xFFFF;
            }
        }
        if (this->tweens() && nextFrame != -1 && this->frameset.length() > nextFrame) {
            secondaryNextFrameIdx = this->frameset[nextFrame];
            if (secondaryNextFrameIdx != 65535) {
                secondaryNextFrameset = SeqTypeList::getAnimFrameset(secondaryNextFrameIdx >> 16);
                secondaryNextFrameIdx &= 0xFFFF;
            }
        }
    }
    jboolean noAlpha = !animFrameset->isAlphaTransformed(frameIdx);
    jboolean noColor = !animFrameset->isColorTransformed(frameIdx);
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
    jvm::Ref<Model> copy = model->copyForEntity(noAlpha, noColor, !this->hasModelTransforms);
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, this->hasModelTransforms);
    if (secondaryFrameset != nullptr) {
        copy->applyAnimation(secondaryFrameset, secondaryFrameIdx, secondaryNextFrameset, secondaryNextFrameIdx, tweenDelta - 1, delay, this->hasModelTransforms);
    }
    return copy;
}

// client!tk.a (IIIILclient!ak;I)Lclient!ak;
jvm::Ref<Model> SeqType::animateLocGl(jint nextFrame, jint frame, jint tweenDelta, jint locInfo, jvm::Ref<Model> model) {
    jint delay = this->frameDelay[frame];
    jint frameId = this->frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    jint frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForEntity(true, true, true);
    }
    jint rotation = locInfo & 0x3;
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (this->tweens() && nextFrame != -1 && nextFrame < this->frames.length()) {
        jint nextFrameId = this->frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForEntity(seq1, !animFrameset->isColorTransformed(frameIdx), !this->hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq4 = [&]() -> jboolean { jboolean seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForEntity(seq4, [&]() -> jboolean { jboolean seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !this->hasModelTransforms); }();
    }
    if (this->hasModelTransforms && GlRenderer::enabled) {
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
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, this->hasModelTransforms);
    if (this->hasModelTransforms && GlRenderer::enabled) {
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

// client!tk.b (B)V
void SeqType::postDecode() {
    if (this->looptype == -1) {
        if (this->framegroup == nullptr) {
            this->looptype = 0;
        } else {
            this->looptype = 2;
        }
    }
    if (this->movetype == -1) {
        if (this->framegroup == nullptr) {
            this->movetype = 0;
        } else {
            this->movetype = 2;
        }
    }
}

// client!tk.a (IIIBLclient!ak;)Lclient!ak;
jvm::Ref<Model> SeqType::animateSpotAnim(jint nextFrame, jint tweenDelta, jint frame, jvm::Ref<Model> model) {
    jint delay = this->frameDelay[frame];
    jint frameId = this->frames[frame];
    jvm::Ref<AnimFrameset> animFrameset = SeqTypeList::getAnimFrameset(frameId >> 16);
    jint frameIdx = frameId & 0xFFFF;
    if (animFrameset == nullptr) {
        return model->copyForAnimation(true, true, true);
    }
    jvm::Ref<AnimFrameset> nextAnimFrameset = nullptr;
    if (this->tweens() && nextFrame != -1 && this->frames.length() > nextFrame) {
        jint nextFrameId = this->frames[nextFrame];
        nextAnimFrameset = SeqTypeList::getAnimFrameset(nextFrameId >> 16);
        nextFrame = nextFrameId & 0xFFFF;
    }
    jvm::Ref<Model> copy;
    if (nextAnimFrameset == nullptr) {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq1 = !animFrameset->isAlphaTransformed(frameIdx); return model->copyForAnimation(seq1, !animFrameset->isColorTransformed(frameIdx), !this->hasModelTransforms); }();
    } else {
        copy = [&]() -> jvm::Ref<Model> { jboolean seq4 = [&]() -> jboolean { jboolean seq2 = !animFrameset->isAlphaTransformed(frameIdx); return seq2 & !nextAnimFrameset->isAlphaTransformed(nextFrame); }(); return model->copyForAnimation(seq4, [&]() -> jboolean { jboolean seq3 = !animFrameset->isColorTransformed(frameIdx); return seq3 & !nextAnimFrameset->isColorTransformed(nextFrame); }(), !this->hasModelTransforms); }();
    }
    copy->applyAnimation(animFrameset, frameIdx, nextAnimFrameset, nextFrame, tweenDelta - 1, delay, this->hasModelTransforms);
    return copy;
}

// client!tk.a (IBLclient!wa;)V
void SeqType::decode(jint opcode, jvm::Ref<Buffer> buffer) {
    jint count = 0;
    jint i = 0;
    if (opcode == 1) {
        count = buffer->g2();
        this->frameDelay = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->frameDelay[i] = buffer->g2();
        }
        this->frames = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->frames[i] = buffer->g2();
        }
        for (i = 0; i < count; i++) {
            this->frames[i] += buffer->g2() << 16;
        }
    } else if (opcode == 2) {
        this->replayoff = buffer->g2();
    } else if (opcode == 3) {
        this->framegroup = jvm::JArray<jboolean>(256);
        count = buffer->g1();
        for (i = 0; i < count; i++) {
            this->framegroup[buffer->g1()] = true;
        }
    } else if (opcode == 4) {
        this->stretches = true;
    } else if (opcode == 5) {
        this->priority = buffer->g1();
    } else if (opcode == 6) {
        this->mainhand = buffer->g2();
    } else if (opcode == 7) {
        this->offhand = buffer->g2();
    } else if (opcode == 8) {
        this->replaycount = buffer->g1();
    } else if (opcode == 9) {
        this->looptype = buffer->g1();
    } else if (opcode == 10) {
        this->movetype = buffer->g1();
    } else if (opcode == 11) {
        this->exactmove = buffer->g1();
    } else if (opcode == 12) {
        count = buffer->g1();
        this->frameset = jvm::JArray<jint>(count);
        for (i = 0; i < count; i++) {
            this->frameset[i] = buffer->g2();
        }
        for (i = 0; i < count; i++) {
            this->frameset[i] += buffer->g2() << 16;
        }
    } else if (opcode == 13) {
        count = buffer->g2();
        this->soundeffect = jvm::JArray<jvm::JArray<jint> >(count);
        for (i = 0; i < count; i++) {
            jint soundCount = buffer->g1();
            if (soundCount > 0) {
                this->soundeffect[i] = jvm::JArray<jint>(soundCount);
                this->soundeffect[i][0] = buffer->g3();
                for (jint j = 1; j < soundCount; j++) {
                    this->soundeffect[i][j] = buffer->g2();
                }
            }
        }
    } else if (opcode == 14) {
        this->hasModelTransforms = true;
    } else if (opcode == 15) {
        this->tween = true;
    } else if (opcode == 16) {
        this->updateShadows = true;
    }
}

// static initializers, in Java's textual order
void SeqType::clinit() {
    applyTweening = GlobalConfig::USE_TWEENING;
}


} // namespace rt4
