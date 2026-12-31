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
#include "ui/LayerParts.h"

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
    const int id = c.model->seqId == -1 && c.model->activeSeqId == -1 ? -1 : OldScripts::isActive(client, c) ? c.model->activeSeqId : c.model->seqId;
    const Ref<SeqType> seq = id == -1 ? Ref<SeqType>() : client.seqTypes.get(id);
    if (seq == nullptr) return;
    Component::ModelView& model = c.model.edit();
    model.seqCycle += client.gameLoop.undrawnCycles;
    while (model.seqCycle > seq->frameDelay.at(model.seqFrame)) {
        model.seqCycle -= seq->frameDelay.at(model.seqFrame);
        model.seqFrame = frameAfter(*seq, model.seqFrame, 0);
        model.seqNextFrame = frameAfter(*seq, model.seqFrame, -1);
        client.interfaces.redraw(c);
    }
}

// Two speeds in one number
void turn(Client& client, Component& c) {
    if (c.model->rotationSpeed == 0 || c.isNewer) return;
    c.model.set(&Component::ModelView::xAngle, (c.model->xAngle + (c.model->rotationSpeed >> 16) * client.gameLoop.undrawnCycles) & 0x7FF);
    c.model.set(&Component::ModelView::yAngle, (c.model->yAngle + (int16_t)c.model->rotationSpeed * client.gameLoop.undrawnCycles) & 0x7FF);
    client.interfaces.redraw(c);
}

void updateLayer(Client& client, const Array<Ref<Component>>& components, int layer) {
    const LayerParts parts(components, layer);
    for (int i = parts.first(); i != -1; i = parts.after(i)) {
        const Ref<Component> component = components.at(i);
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
        component->model.set(&Component::ModelView::seqFrame, 0);
        component->model.set(&Component::ModelView::seqCycle, 0);
        component->model.set(&Component::ModelView::seqNextFrame, 1);
    }
}

void InterfaceAnimation::update(Client& client, int id) {
    if (client.interfaces.load(id)) updateLayer(client, client.interfaces.components.at(id), NO_LAYER);
}

} // namespace rt4
