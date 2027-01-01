#include "config/Animation.h"

#include "client/Client.h"
#include "config/BasType.h"
#include "config/GlobalConfig.h"
#include "config/SeqTypeList.h"
#include "core/Arithmetic.h"
#include "core/UniqueArray.h"
#include "graphics/AnimFrameset.h"
#include "graphics/Model.h"

namespace rt4 {

void Animation::start(int seq, int newDelay) {
    id = seq;
    frame = 0;
    nextFrame = 1;
    time = 0;
    delay = newDelay;
    replays = 0;
}

AnimationFrame Animation::now(Client& client) const { return id == -1 ? AnimationFrame() : AnimationFrame(client.seqTypes.get(id), frame, nextFrame, time); }

namespace {

struct Changes {
    bool alpha = false, colors = false, normals = false;

    void add(const Ref<AnimFrameset>& frameset, int frame) {
        if (frameset == nullptr) return;
        alpha |= frameset->frame(frame)->changesAlpha;
        colors |= frameset->frame(frame)->changesColors;
    }
};

// Between two frames
struct Step {
    Ref<AnimFrameset> from, to;  // to may be missing
    int fromFrame = -1, toFrame = -1;
    int time = 0, duration = 0;
    bool turnsNormals = false;

    Step() {}
    Step(Client& client, const AnimationFrame& at, bool isPart, Changes& changes) {
        if (at.seq == nullptr) return;
        const SeqType& seq = *at.seq;
        const int id = seq.frames[at.frame];
        from = client.seqTypes.getAnimFrameset(id, seq);
        fromFrame = id & 0xFFFF;
        time = at.time - 1;
        turnsNormals = seq.hasModelTransforms;
        changes.add(from, fromFrame);
        if (from != nullptr) changes.normals |= turnsNormals;
        if (!seq.tweens(client) || at.nextFrame == -1 || at.nextFrame >= seq.frames.length()) return;
        const int nextId = seq.frames[at.nextFrame];
        duration = seq.frameDelay.at(at.frame);
        toFrame = nextId & 0xFFFF;
        // For a whole body the original looks in frameset 0 when the next frame is from another one.
        // A console keeps only the frames that were asked for, and another animation may have asked for the first of the two alone.
        if (ushr(nextId, 16) == ushr(id, 16)) to = from == nullptr || from->has(toFrame) ? from : client.seqTypes.getAnimFrameset(nextId, seq);
        else to = client.seqTypes.getAnimFrameset(isPart ? nextId : toFrame, seq);
        changes.add(to, toFrame);
    }
};

} // namespace

Ref<Model> animateBody(Client& client, const Ref<Model>& model, const BodyPose& pose, const BasType* bas, bool& hasFailed) {
    KeptPose* const kept = pose.kept;
    if (pose.showsKept && kept->of == model) {
        const Ref<Model> again = model->copyForEntity(client, true, true, true);
        if (again->packedToShow() != nullptr) {
            again->showAgain(kept->model);
            return again;
        }
    }
    Changes changes;
    bool isStill = pose.action.seq == nullptr && pose.movement.seq == nullptr;
    Step parts[BodyPose::PARTS];
    for (int i = 0; pose.parts != nullptr && i < BodyPose::PARTS; i++) {
        const AnimationFrame at = pose.parts[i].now(client);
        if (at.seq == nullptr || at.seq->frames.empty()) continue;
        parts[i] = Step(client, at, true, changes);
        isStill = false;
        hasFailed |= parts[i].from != nullptr;
    }
    if (isStill) {
        if (kept != nullptr) kept->of = nullptr;
        return nullptr;
    }
    const Step action(client, pose.action, false, changes), movement(client, pose.movement, false, changes);

    const Ref<Model> animated = model->copyForEntity(client, !changes.alpha, !changes.colors, !changes.normals);
    // After the copy, which shows in what is drawn later (they share memory)
    if (pose.parts != nullptr) {
        if (client.config.keepsMistakes && hasFailed && (bas == nullptr || !bas->placesParts())) throw CannotDraw();
        hasFailed = false;
    }
    for (int i = 0; i < BodyPose::PARTS; i++) {
        const Step& part = parts[i];
        if (part.from == nullptr) continue;
        const UniqueArray<int> matrix = bas == nullptr ? UniqueArray<int>() : bas->parts[i].matrix();
        animated->applyMaskedAnimation(client, part.from, part.fromFrame, part.to, part.toFrame, part.time, part.duration, 1 << i, part.turnsNormals, matrix);
    }
    if (action.from != nullptr && movement.from != nullptr) {
        animated->applyDualAnimation(client, action.from, action.fromFrame, action.to, action.toFrame, action.time, action.duration,
                                     movement.from, movement.fromFrame, movement.to, movement.toFrame, movement.time, movement.duration,
                                     pose.action.seq->framegroup, action.turnsNormals || movement.turnsNormals);
    } else {
        const Step& only = action.from != nullptr ? action : movement;
        if (only.from != nullptr) animated->applyAnimation(client, only.from, only.fromFrame, only.to, only.toFrame, only.time, only.duration, only.turnsNormals);
    }
    if (kept != nullptr) {
        const bool canKeep = animated->packedToShow() != nullptr && !changes.alpha && !changes.colors && !changes.normals;
        kept->of = canKeep ? model : Ref<Model>();
        if (canKeep) animated->keep(kept->model);
    }
    return animated;
}

} // namespace rt4
