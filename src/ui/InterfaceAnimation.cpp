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

void animate(Client& client, Component& c) {
    const int id = c.modelSeqId == -1 && c.activeModelSeqId == -1 ? -1 : OldScripts::isActive(client, c) ? c.activeModelSeqId : c.modelSeqId;
    const Ref<SeqType> seq = id == -1 ? Ref<SeqType>() : client.seqTypes.get(id);
    if (seq == nullptr) return;
    c.seqCycle += client.gameLoop.undrawnCycles;
    while (c.seqCycle > seq->frameDelay.at(c.seqFrame)) {
        c.seqCycle -= seq->frameDelay.at(c.seqFrame);
        c.seqFrame = frameAfter(*seq, c.seqFrame, 0);
        c.seqNextFrame = frameAfter(*seq, c.seqFrame, -1);
        client.interfaces.redraw(c);
    }
}

// Two speeds in one number
void turn(Client& client, Component& c) {
    if (c.modelRotationSpeed == 0 || c.isNewer) return;
    c.modelXAngle = (c.modelXAngle + (c.modelRotationSpeed >> 16) * client.gameLoop.undrawnCycles) & 0x7FF;
    c.modelYAngle = (c.modelYAngle + (int16_t)c.modelRotationSpeed * client.gameLoop.undrawnCycles) & 0x7FF;
    client.interfaces.redraw(c);
}

void updateLayer(Client& client, const Array<Ref<Component>>& components, int layer) {
    for (const Ref<Component>& component : components) {
        if (component == nullptr || component->layer != layer) continue;
        Component& c = *component;
        if (client.interfaces.isHidden(c) && (c.isNewer || (c.type == Component::LAYER && component != client.interfaceInput.hovered))) continue;
        if (c.type == Component::LAYER) {
            updateLayer(client, components, c.id);
            if (c.children != nullptr) updateLayer(client, c.children, c.id);
            const OpenInterface* const opened = client.interfaces.openInterfaces.get(c.id);
            if (opened != nullptr) InterfaceAnimation::update(client, opened->interfaceId);
        } else if (c.type == Component::MODEL) {
            animate(client, c);
            turn(client, c);
        }
    }
}

} // namespace

void InterfaceAnimation::restart(Client& client, int id) {
    if (!client.interfaces.load(id)) return;
    for (const Ref<Component>& component : client.interfaces.components.at(id)) {
        if (component == nullptr) continue;
        component->seqFrame = component->seqCycle = 0;
        component->seqNextFrame = 1;
    }
}

void InterfaceAnimation::update(Client& client, int id) {
    if (client.interfaces.load(id)) updateLayer(client, client.interfaces.components.at(id), NO_LAYER);
}

} // namespace rt4
