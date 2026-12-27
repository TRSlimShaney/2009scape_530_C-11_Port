#include "ui/InterfaceAnimation.h"

#include "client/Client.h"
#include <cstdint>

#include "client/GameLoop.h"
#include "config/SeqType.h"
#include "config/SeqTypeList.h"
#include "core/Array.h"
#include "script/OldScripts.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/InterfaceInput.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int NO_LAYER = -1;

// The one after it, by which the last is followed by an earlier one. If that is wrong: other.
int frameAfter(const SeqType& seq, int frame, int other) {
    const int count = seq.frames.length();
    if (++frame < count) return frame;
    frame -= seq.replayoff;
    return frame < 0 || frame >= count ? other : frame;
}

void animate(Component& c) {
    const int id = c.modelSeqId == -1 && c.activeModelSeqId == -1 ? -1 : OldScripts::isActive(c) ? c.activeModelSeqId : c.modelSeqId;
    const Ref<SeqType> seq = id == -1 ? Ref<SeqType>() : theClient().seqTypes.get(id);
    if (seq == nullptr) return;
    c.seqCycle += theClient().gameLoop.undrawnCycles;
    while (c.seqCycle > seq->frameDelay.at(c.seqFrame)) {
        c.seqCycle -= seq->frameDelay.at(c.seqFrame);
        c.seqFrame = frameAfter(*seq, c.seqFrame, 0);
        c.seqNextFrame = frameAfter(*seq, c.seqFrame, -1);
        theClient().interfaces.redraw(c);
    }
}

// Two speeds in one number
void turn(Component& c) {
    if (c.modelRotationSpeed == 0 || c.isNewer) return;
    c.modelXAngle = (c.modelXAngle + (c.modelRotationSpeed >> 16) * theClient().gameLoop.undrawnCycles) & 0x7FF;
    c.modelYAngle = (c.modelYAngle + (int16_t)c.modelRotationSpeed * theClient().gameLoop.undrawnCycles) & 0x7FF;
    theClient().interfaces.redraw(c);
}

void updateLayer(const Array<Ref<Component>>& components, int layer) {
    for (const Ref<Component>& component : components) {
        if (component == nullptr || component->layer != layer) continue;
        Component& c = *component;
        if (theClient().interfaces.isHidden(c) && (c.isNewer || (c.type == Component::LAYER && component != theClient().interfaceInput.hovered))) continue;
        if (c.type == Component::LAYER) {
            updateLayer(components, c.id);
            if (c.children != nullptr) updateLayer(c.children, c.id);
            const OpenInterface* const opened = theClient().interfaces.openInterfaces.get(c.id);
            if (opened != nullptr) InterfaceAnimation::update(opened->interfaceId);
        } else if (c.type == Component::MODEL) {
            animate(c);
            turn(c);
        }
    }
}

} // namespace

void InterfaceAnimation::restart(int id) {
    if (!theClient().interfaces.load(id)) return;
    for (const Ref<Component>& component : theClient().interfaces.components.at(id)) {
        if (component == nullptr) continue;
        component->seqFrame = component->seqCycle = 0;
        component->seqNextFrame = 1;
    }
}

void InterfaceAnimation::update(int id) {
    if (theClient().interfaces.load(id)) updateLayer(theClient().interfaces.components.at(id), NO_LAYER);
}

} // namespace rt4
