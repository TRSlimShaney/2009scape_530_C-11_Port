#include "ui/DelayedStateChange.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdint>
#include <list>
#include <unordered_map>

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

int64_t keyOf(DelayedStateChange::Kind kind, int id) { return (int64_t)kind << 32 | (uint32_t)id; }

} // namespace

struct DelayedStateChange::Hidden {
    Changes ready;    // from the server, with no change of the client's before them
    Changes waiting;  // the client's, in order of time, and the server's that came after one

    // Not in the original: where each is. Scripts change hundreds when the game is entered, and each was looked for among all of them.
    struct Place {
        Changes* list;
        Changes::iterator change;
    };
    std::unordered_map<int64_t, Place> places;

    Place& find(Kind kind, int id, Changes& otherwise) {  // or a new one at the end of a list
        const auto added = places.emplace(keyOf(kind, id), Place());
        Place& place = added.first->second;
        if (added.second) {
            place = {&otherwise, otherwise.insert(otherwise.end(), Change())};
            place.change->kind = kind;
            place.change->id = id;
        }
        return place;
    }
    Change takeFirst(Changes& list) {
        const Change change = list.front();
        list.pop_front();
        places.erase(keyOf(change.kind, change.id));
        return change;
    }
};

namespace {

typedef DelayedStateChange::Hidden Hidden;

Change& changeFromServer(Hidden& my, DelayedStateChange::Kind kind, int id) {
    Change& change = *my.find(kind, id, my.ready).change;
    change.isFromServer = true;
    return change;
}

void applyToComponent(Client& client, const Change& change) {
    const Ref<Component> component = client.interfaces.getComponent(change.id);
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
            changed = component->model.set(&Component::ModelView::kind, change.first);
            changed |= component->model.set(&Component::ModelView::frameCycle, change.second);
            changed |= component->model.set(&Component::ModelView::id, change.third);
            break;
        case DelayedStateChange::ANIMATION:
            changed = component->model->seqId != change.first || change.first == -1;
            if (changed) {
                component->model.set(&Component::ModelView::seqId, change.first);
                component->model.set(&Component::ModelView::seqFrame, 0);
                component->model.set(&Component::ModelView::seqNextFrame, 1);
                component->model.set(&Component::ModelView::seqCycle, 0);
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
            changed = component->model.set(&Component::ModelView::xAngle, change.first);
            changed |= component->model.set(&Component::ModelView::yAngle, change.second);
            changed |= component->model.set(&Component::ModelView::zoom, change.third);
            if (changed && component->objId != -1) {
                const int width = component->model->viewportWidth > 0 ? component->model->viewportWidth : component->baseWidth;
                if (width > 0) component->model.set(&Component::ModelView::zoom, component->model->zoom * 32 / width);
            }
            break;
        case DelayedStateChange::OBJECT:
            changed = set(component->objId, change.first);
            changed |= set(component->objCount, change.second);
            break;
        case DelayedStateChange::MODEL_OFFSET:
            changed = component->model.set(&Component::ModelView::xOffset, change.first);
            changed |= component->model.set(&Component::ModelView::yOffset, change.second);
            changed |= component->model.set(&Component::ModelView::zOffset, change.third);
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
            component->model.set(&Component::ModelView::rotationSpeed, change.first);
            break;
        default:
            break;
    }
    if (changed) client.interfaces.redraw(*component);
}

void apply(Client& client, const Change& change) {
    if (change.kind == DelayedStateChange::VARC) {
        if (change.id >= client.varcs.varcs.length()) return;
        client.varcs.varcs.at(change.id) = change.first;
        client.varcs.updates.add(change.id);
    } else if (change.kind == DelayedStateChange::VARC_STRING) {
        if (change.id >= client.varcs.varcstrs.length()) return;
        client.varcs.varcstrs.at(change.id) = change.text;
        client.varcs.stringUpdates.add(change.id);
    } else {
        applyToComponent(client, change);
    }
}

} // namespace

DelayedStateChange::DelayedStateChange(Client& client) : client_(client), hidden(new Hidden()) {}
DelayedStateChange::~DelayedStateChange() = default;

void DelayedStateChange::clear() {
    Hidden& my = *hidden;
    my.ready.clear();
    my.waiting.clear();
    my.places.clear();
}

void DelayedStateChange::fromServer(Kind kind, int id, int first, int second, int third) {
    Hidden& my = *hidden;
    Change& change = changeFromServer(my, kind, id);
    change.first = first;
    change.second = second;
    change.third = third;
}

void DelayedStateChange::fromServer(Kind kind, int id, const Text& text) {
    Hidden& my = *hidden;
    changeFromServer(my, kind, id).text = text;
}

void DelayedStateChange::fromClient(Kind kind, int id) {
    Hidden& my = *hidden;
    Hidden::Place& place = my.find(kind, id, my.ready);
    place.change->time = MonotonicClock::currentTimeMillis() + DELAY;
    my.waiting.splice(my.waiting.end(), *place.list, place.change);
    place.list = &my.waiting;
}

void DelayedStateChange::applyAll() {
    Hidden& my = *hidden;
    while (!my.ready.empty()) {
        apply(client_, my.takeFirst(my.ready));
    }
    while (!my.waiting.empty() && my.waiting.front().time <= MonotonicClock::currentTimeMillis()) {
        const Change change = my.takeFirst(my.waiting);
        if (change.isFromServer) apply(client_, change);
    }
}

} // namespace rt4
