#include "ui/Dragging.h"

#include "client/Client.h"
#include <algorithm>
#include <cstdlib>

#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "config/ServerActiveProperties.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"

namespace rt4 {

namespace {

// What it can be dragged in, if the server says so
Ref<Component> areaByServer(Client& client, const Component& component) {
    const int depth = client.interfaces.getServerActiveProperties(component).getDragDepth();
    if (depth == 0) return nullptr;
    Ref<Component> around = client.interfaces.getComponent(component.layer);
    for (int i = 1; i < depth && around != nullptr; i++) around = client.interfaces.getComponent(around->layer);
    return around;
}

Ref<Component> areaOf(Client& client, const Component& component) {
    const Ref<Component> area = areaByServer(client, component);
    return area != nullptr ? area : client.interfaces.getComponent(component.handling->dragParentId, component.handling->dragParentChild);
}

int within(int value, int start, int length, int itemLength) {
    return std::min(std::max(value, start), start + length - itemLength);
}

void runHook(Client& client, const Ref<Component>& source, const ScriptCall& call, const Ref<Component>& target, int x, int y) {
    HookRequest request(source, call, x, y);
    request.target = target;
    ScriptRunner::run(client, request);
}

void drop(Client& client, const Ref<Component>& component, int x, int y) {
    if (component->scripts.has(ScriptCalls::DRAG_RELEASE)) runHook(client, component, component->scripts.get(ScriptCalls::DRAG_RELEASE), client.dragging.target, x, y);
    if (client.dragging.target == nullptr || areaByServer(client, *component) == nullptr) return;
    Packet& out = client.protocol.outboundBuffer;
    out.p1isaac(ClientProt::DROP_COMPONENT);
    out.mp4(component->id);
    out.ip2(client.dragging.target->childId);
    out.p4(client.dragging.target->id);
    out.ip2(component->childId);
}

} // namespace

struct Dragging::Hidden {
    Dragging::Point grab{0, 0};  // where on the component the mouse holds it
    Dragging::Point component{0, 0}, area{-1, 0};
    bool isComponentFound = false, isAreaFound = false;
};

namespace {

typedef Dragging::Hidden Hidden;

} // namespace

Dragging::Dragging(Client& client) : client_(client), hidden(new Hidden()) {}
Dragging::~Dragging() = default;

void Dragging::start(const Ref<Component>& taken, int grabX, int grabY) {
    Hidden& my = *hidden;
    if (component != nullptr || client_.miniMenu.isOpen || taken == nullptr) return;
    const Ref<Component> around = areaOf(client_, *taken);
    if (around == nullptr) return;
    component = taken;
    area = around;
    my.grab = Point{grabX, grabY};
    hasMoved = false;
    cycles = 0;
}

void Dragging::cancel() { component = area = nullptr; }

void Dragging::startSearch() {
    Hidden& my = *hidden;
    target = nullptr;
    my.isComponentFound = my.isAreaFound = false;
}

void Dragging::foundComponent(int x, int y) {
    Hidden& my = *hidden;
    my.component = Point{x, y};
    my.isComponentFound = true;
}

void Dragging::foundArea(int x, int y) {
    Hidden& my = *hidden;
    my.area = Point{x, y};
    my.isAreaFound = true;
}

bool Dragging::isAreaFound() { Hidden& my = *hidden; return my.isAreaFound; }

Dragging::Point Dragging::position() {
    Hidden& my = *hidden;
    return Point{within(client_.mouse.lastMouseX - my.grab.x, my.area.x, area->width, component->width),
                 within(client_.mouse.lastMouseY - my.grab.y, my.area.y, area->height, component->height)};
}

void Dragging::update() {
    Hidden& my = *hidden;
    if (component == nullptr) return;
    client_.interfaces.redraw(*component);
    cycles++;
    if (!my.isComponentFound || !my.isAreaFound) {
        if (cycles > 1) component = nullptr;
        return;
    }

    const Point at = position();
    const int moved = std::max(std::abs(at.x - my.component.x), std::abs(at.y - my.component.y));
    if (cycles > component->handling->dragDeadtime && moved > component->handling->dragDeadzone) hasMoved = true;

    const int x = at.x - my.area.x + area->scrollX, y = at.y - my.area.y + area->scrollY;
    if (hasMoved && component->scripts.has(ScriptCalls::DRAG_START)) runHook(client_, component, component->scripts.get(ScriptCalls::DRAG_START), nullptr, x, y);
    if (client_.mouse.pressedButton != 0) return;
    if (hasMoved) {
        drop(client_, component, x, y);
    } else {
        client_.miniMenu.click();
    }
    component = nullptr;
}

} // namespace rt4
