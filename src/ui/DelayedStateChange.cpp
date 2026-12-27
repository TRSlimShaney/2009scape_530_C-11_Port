#include "ui/DelayedStateChange.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <list>

#include "config/VarcDomain.h"
#include "core/MonotonicClock.h"
#include "core/Object.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"

namespace rt4 {

namespace {

const int DELAY = 500;  // milliseconds

struct Change {
    DelayedStateChange::Kind kind;
    int id;
    bool isFromServer;
    int64_t time;  // when to apply it
    int first, second, third;
    Text text;
};
typedef std::list<Change> Changes;

Changes s_ready;    // from the server, with no change of the client's before them
Changes s_waiting;  // the client's, in order of time, and the server's that came after one

Changes::iterator find(Changes& changes, DelayedStateChange::Kind kind, int id) {
    return std::find_if(changes.begin(), changes.end(), [kind, id](const Change& change) { return change.kind == kind && change.id == id; });
}

Change& changeFromServer(DelayedStateChange::Kind kind, int id) {
    Changes::iterator change = find(s_waiting, kind, id);
    if (change == s_waiting.end()) {
        change = find(s_ready, kind, id);
        if (change == s_ready.end()) {
            change = s_ready.insert(s_ready.end(), Change());
            change->kind = kind;
            change->id = id;
        }
    }
    change->isFromServer = true;
    return *change;
}

void applyToComponent(const Change& change) {
    const Ref<Component> component = theClient().interfaces.getComponent(change.id);
    if (component == nullptr) return;
    // sets a member; whether that changed it
    const auto set = [](int& member, int value) {
        const bool changes = member != value;
        member = value;
        return changes;
    };
    bool changed = false;
    switch (change.kind) {
        case DelayedStateChange::TEXT:
            changed = component->text != change.text;
            component->text = change.text;
            break;
        case DelayedStateChange::MODEL:
            changed = set(component->modelType, change.first);
            changed |= set(component->modelFrameCycle, change.second);
            changed |= set(component->modelId, change.third);
            break;
        case DelayedStateChange::ANIMATION:
            changed = component->modelSeqId != change.first || change.first == -1;
            if (changed) {
                component->modelSeqId = change.first;
                component->seqFrame = 0;
                component->seqNextFrame = 1;
                component->seqCycle = 0;
            }
            break;
        case DelayedStateChange::COLOR: {
            const int red = (change.first >> 10) & 0x1F, green = (change.first >> 5) & 0x1F, blue = change.first & 0x1F;
            changed = set(component->color, (red << 19) + (green << 11) + (blue << 3));
            break;
        }
        case DelayedStateChange::HIDDEN:
            changed = component->hidden != (change.first == 1);
            component->hidden = change.first == 1;
            break;
        case DelayedStateChange::VIEW:
            changed = set(component->modelXAngle, change.first);
            changed |= set(component->modelYAngle, change.second);
            changed |= set(component->modelZoom, change.third);
            if (changed && component->objId != -1) {
                const int width = component->modelViewportWidth > 0 ? component->modelViewportWidth : component->baseWidth;
                if (width > 0) component->modelZoom = component->modelZoom * 32 / width;
            }
            break;
        case DelayedStateChange::OBJECT:
            changed = set(component->objId, change.first);
            changed |= set(component->objCount, change.second);
            break;
        case DelayedStateChange::MODEL_OFFSET:
            changed = set(component->modelXOffset, change.first);
            changed |= set(component->modelYOffset, change.second);
            changed |= set(component->modelZOffset, change.third);
            break;
        case DelayedStateChange::POSITION:
            component->x = component->baseX = change.first;
            component->y = component->baseY = change.second;
            component->yMode = component->xMode = 0;
            changed = true;
            break;
        case DelayedStateChange::SCROLL:
            if (component->type != 0) return;
            changed = set(component->scrollY, std::max(0, std::min(change.first, component->contentHeight - component->height)));
            break;
        case DelayedStateChange::ROTATION:
            component->modelRotationSpeed = change.first;
            break;
        default:
            break;
    }
    if (changed) theClient().interfaces.redraw(*component);
}

void apply(const Change& change) {
    if (change.kind == DelayedStateChange::VARC) {
        if (change.id >= theClient().varcs.varcs.length()) return;
        theClient().varcs.varcs.at(change.id) = change.first;
        theClient().varcs.updates.add(change.id);
    } else if (change.kind == DelayedStateChange::VARC_STRING) {
        if (change.id >= theClient().varcs.varcstrs.length()) return;
        theClient().varcs.varcstrs.at(change.id) = change.text;
        theClient().varcs.stringUpdates.add(change.id);
    } else {
        applyToComponent(change);
    }
}

} // namespace

void DelayedStateChange::clear() {
    s_ready.clear();
    s_waiting.clear();
}

void DelayedStateChange::fromServer(Kind kind, int id, int first, int second, int third) {
    Change& change = changeFromServer(kind, id);
    change.first = first;
    change.second = second;
    change.third = third;
}

void DelayedStateChange::fromServer(Kind kind, int id, const Text& text) {
    changeFromServer(kind, id).text = text;
}

void DelayedStateChange::fromClient(Kind kind, int id) {
    Changes* from = &s_waiting;
    Changes::iterator change = find(s_waiting, kind, id);
    if (change == s_waiting.end()) {
        from = &s_ready;
        change = find(s_ready, kind, id);
    }
    if (change == from->end()) {
        change = from->insert(from->end(), Change());
        change->kind = kind;
        change->id = id;
    }
    change->time = MonotonicClock::currentTimeMillis() + DELAY;
    s_waiting.splice(s_waiting.end(), *from, change);
}

void DelayedStateChange::applyAll() {
    while (!s_ready.empty()) {
        const Change change = s_ready.front();
        s_ready.pop_front();
        apply(change);
    }
    while (!s_waiting.empty() && s_waiting.front().time <= MonotonicClock::currentTimeMillis()) {
        const Change change = s_waiting.front();
        s_waiting.pop_front();
        if (change.isFromServer) apply(change);
    }
}

} // namespace rt4
