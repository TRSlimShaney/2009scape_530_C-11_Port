#include "ui/Dragging.h"

#include <algorithm>
#include <cstdlib>

#include "config/VarpDomain.h"
#include "core/Packet.h"
#include "net/ClientProt.h"
#include "net/Protocol.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Component.h"
#include "ui/InterfaceList.h"
#include "ui/MiniMenu.h"
#include "ui/Mouse.h"

namespace rt4 {

namespace {

Dragging::Point s_grab{0, 0};  // where on the component the mouse holds it
Dragging::Point s_component{0, 0}, s_area{-1, 0};
bool s_isComponentFound = false, s_isAreaFound = false;

Ref<Component> areaOf(const Ref<Component>& component) {
    const Ref<Component> parent = InterfaceList::getDragRenderParent(component);
    return parent != nullptr ? parent : component->dragParent;
}

int within(int value, int start, int length, int itemLength) {
    return std::min(std::max(value, start), start + length - itemLength);
}

void runHook(const Ref<Component>& source, const ScriptCall& call, const Ref<Component>& target, int x, int y) {
    const Ref<HookRequest> request = makeRef<HookRequest>();
    request->source = source;
    request->target = target;
    request->arguments = call;
    request->mouseX = x;
    request->mouseY = y;
    ScriptRunner::run(request);
}

void drop(const Ref<Component>& component, int x, int y) {
    if (component->onDragRelease != nullptr) runHook(component, component->onDragRelease, Dragging::target, x, y);
    if (Dragging::target == nullptr || InterfaceList::getDragRenderParent(component) == nullptr) return;
    Packet& out = *Protocol::outboundBuffer;
    out.p1isaac(ClientProt::DROP_COMPONENT);
    out.mp4(component->id);
    out.ip2(Dragging::target->createdComponentId);
    out.p4(Dragging::target->id);
    out.ip2(component->createdComponentId);
}

} // namespace

Ref<Component> Dragging::component;
Ref<Component> Dragging::area;
Ref<Component> Dragging::target;
bool Dragging::hasMoved = false;
int Dragging::cycles = 0;

void Dragging::start(const Ref<Component>& taken, int grabX, int grabY) {
    if (component != nullptr || MiniMenu::isOpen || taken == nullptr) return;
    const Ref<Component> around = areaOf(taken);
    if (around == nullptr) return;
    component = taken;
    area = around;
    s_grab = Point{grabX, grabY};
    hasMoved = false;
    cycles = 0;
}

void Dragging::cancel() { component = area = nullptr; }

void Dragging::startSearch() {
    target = nullptr;
    s_isComponentFound = s_isAreaFound = false;
}

void Dragging::foundComponent(int x, int y) {
    s_component = Point{x, y};
    s_isComponentFound = true;
}

void Dragging::foundArea(int x, int y) {
    s_area = Point{x, y};
    s_isAreaFound = true;
}

bool Dragging::isAreaFound() { return s_isAreaFound; }

Dragging::Point Dragging::position() {
    return Point{within(Mouse::lastMouseX - s_grab.x, s_area.x, area->width, component->width),
                 within(Mouse::lastMouseY - s_grab.y, s_area.y, area->height, component->height)};
}

void Dragging::update() {
    if (component == nullptr) return;
    InterfaceList::redraw(component);
    cycles++;
    if (!s_isComponentFound || !s_isAreaFound) {
        if (cycles > 1) component = nullptr;
        return;
    }

    const Point at = position();
    const int moved = std::max(std::abs(at.x - s_component.x), std::abs(at.y - s_component.y));
    if (cycles > component->dragDeadtime && moved > component->dragDeadzone) hasMoved = true;

    const int x = at.x - s_area.x + area->scrollX, y = at.y - s_area.y + area->scrollY;
    if (hasMoved && component->onDragStart != nullptr) runHook(component, component->onDragStart, nullptr, x, y);
    if (Mouse::pressedButton != 0) return;
    if (hasMoved) {
        drop(component, x, y);
    } else if ((VarpDomain::mouseButtons == 1 || MiniMenu::isComponentOptionAction(MiniMenu::size - 1)) && MiniMenu::size > 2) {
        MiniMenu::open();
    } else if (MiniMenu::size > 0) {
        MiniMenu::processClick();
    }
    component = nullptr;
}

} // namespace rt4
