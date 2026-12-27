#include "ui/InterfaceList.h"

#include <cstdint>
#include <string>
#include <vector>

#include "cache/Js5.h"
#include "config/ServerActiveProperties.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Buffer.h"
#include "core/ErrorLog.h"
#include "core/Errors.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/OpenInterfaces.h"
#include "ui/InterfaceAnimation.h"
#include "ui/InterfaceLayout.h"
#include "ui/MiniMenu.h"
#include "ui/ScreenAreas.h"
#include "ui/SmaaMenu.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

UniqueArray<bool> s_isLoaded;

Ref<Component> decode(int id, const Array<int8_t>& data) {
    const int NEWER = -1;
    const Ref<Component> component = makeRef<Component>();
    component->id = id;
    Buffer in(data);
    if (data.at(0) == NEWER) component->decodeNewer(in);
    else component->decodeOlder(in);
    return component;
}

// Throws if a layer is in itself, by way of others too: laying it out would never end.
void checkLayers(const Components& components) {
    for (const Ref<Component>& component : components) {
        int depth = 0;
        for (const Component* at = component.get(); at != nullptr && at->layer != -1;) {
            if (++depth > components.length()) throw Error("Layers in each other");
            const int layer = at->layer & 0xFFFF;
            at = layer < components.length() ? components.at(layer).get() : nullptr;
        }
    }
}

bool isOlder(const Components& components) {
    for (const Ref<Component>& component : components) {
        if (component != nullptr) return !component->isNewer;
    }
    return false;
}

void removeProperties(int interfaceId) {
    auto& all = InterfaceList::properties;
    for (auto at = all.begin(); at != all.end();) {
        if ((at->first >> 48 & 0xFFFF) == interfaceId) at = all.erase(at);
        else ++at;
    }
}

void run(const Ref<Component>& component, const ScriptCall& script) {
    if (script != nullptr) ScriptRunner::run(HookRequest(component, script));
}

// Whether it was made by a script, and was removed by one
bool isRemoved(const Component& c) {
    return c.childId >= 0 && InterfaceList::getComponent(c.id, c.childId).get() != &c;
}

// The scripts may close the interface, so it needs a list of its own.
void runScriptsOf(const Components components, InterfaceList::Event event) {
    for (int i = 0; i < components.length(); i++) {
        const Ref<Component> component = components.at(i);
        if (component == nullptr) continue;
        if (component->type == Component::LAYER) {
            if (component->children != nullptr) runScriptsOf(component->children, event);
            const OpenInterface* const opened = InterfaceList::openInterfaces.get(component->id);
            if (opened != nullptr) InterfaceList::runScripts(event, opened->interfaceId);
        }
        if (event == InterfaceList::DIALOG_ABORTED) run(component, component->onDialogAbort);
        else if (component->onWidgetsOpenClose != nullptr && !isRemoved(*component)) run(component, component->onWidgetsOpenClose);
    }
}

void runOpenedOrClosed() {
    if (InterfaceList::topLevelInterface != -1) InterfaceList::runScripts(InterfaceList::OPENED_OR_CLOSED, InterfaceList::topLevelInterface);
}

} // namespace

Borrowed<Js5> InterfaceList::spriteProvider, InterfaceList::fontProvider, InterfaceList::interfaceProvider, InterfaceList::modelProvider;
UniqueArray<Components> InterfaceList::components;
std::unordered_map<int64_t, ServerActiveProperties> InterfaceList::properties;
int InterfaceList::topLevelInterface = -1;
OpenInterfaces InterfaceList::openInterfaces;
Ref<Component> InterfaceList::gameViewportComponent, InterfaceList::waitingComponent;
int InterfaceList::transmitTimer = 1, InterfaceList::miscTransmitAt = 0;

void InterfaceList::init(Js5& fonts, Js5& sprites, Js5& interfaces, Js5& models) {
    fontProvider = fonts;
    spriteProvider = sprites;
    interfaceProvider = interfaces;
    modelProvider = models;
    reset();
}

void InterfaceList::reset() {
    components = UniqueArray<Components>(interfaceProvider->capacity());
    s_isLoaded = UniqueArray<bool>(interfaceProvider->capacity());
}

bool InterfaceList::load(int id) {
    if (s_isLoaded.at(id)) return true;
    if (!interfaceProvider->isGroupReady(id)) return false;
    const int count = interfaceProvider->getGroupCapacity(id);
    if (count > 0) {
        if (components.at(id) == nullptr) components.at(id) = Components(count);
        for (int i = 0; i < count; i++) {
            if (components.at(id)[i] != nullptr) continue;
            const Array<int8_t> data = interfaceProvider->fetchFile(id, i);
            if (data != nullptr) components.at(id)[i] = decode(id << 16 | i, data);
        }
        checkLayers(components.at(id));
        SmaaMenu::addComponents(id);  // not in the original
    }
    s_isLoaded.at(id) = true;
    return true;
}

// The inventories stay: they have the items.
void InterfaceList::unload(int id) {
    if (id < 0 || id >= s_isLoaded.length() || !s_isLoaded[id]) return;
    interfaceProvider->discardUnpacked(id);
    if (components.at(id) == nullptr) return;
    bool isEmpty = true;
    for (Ref<Component>& component : components.at(id)) {
        if (component != nullptr && component->type == Component::INVENTORY) isEmpty = false;
        else component = nullptr;
    }
    if (isEmpty) components.at(id) = nullptr;
    s_isLoaded.at(id) = false;
}

Ref<Component> InterfaceList::getComponent(int id) {
    const int interface = id >> 16, index = id & 0xFFFF;
    if (interface < 0 || interface >= components.length()) return nullptr;
    const auto isThere = [&] { return components.at(interface) != nullptr && index < components.at(interface).length(); };
    try {
        if ((!isThere() || components.at(interface)[index] == nullptr) && !load(interface)) return nullptr;
    } catch (const Error& ex) {
        reportError("interface " + std::to_string(interface), ex);
        return nullptr;
    }
    return isThere() ? components.at(interface)[index] : Ref<Component>();
}

Component& InterfaceList::needComponent(int id) {
    const Ref<Component> component = getComponent(id);
    if (component == nullptr) throw NullError("no component " + std::to_string(id));
    return *component;  // (kept by its interface)
}

Ref<Component> InterfaceList::getComponent(int parentId, int childId) {
    const Ref<Component> parent = getComponent(parentId);
    if (childId == -1) return parent;
    const bool isThere = parent != nullptr && parent->children != nullptr && childId < parent->children.length();
    return isThere ? parent->children.at(childId) : Ref<Component>();
}

Ref<Component> InterfaceList::getParent(const Component& component) {
    if (component.layer != -1) return getComponent(component.layer);
    const OpenInterface* const opened = openInterfaces.find([&](const OpenInterface& each) { return each.interfaceId == component.id >> 16; });
    return opened == nullptr ? Ref<Component>() : getComponent(opened->parentId);
}

bool InterfaceList::isHidden(const Component& component) {
    // With a cheat, all that does something is to be seen.
    if (Cheat::qaOpTest && (component.type == Component::LAYER || getServerActiveProperties(component).events != 0)) return false;
    return component.hidden;
}

void InterfaceList::redraw(const Component& component) {
    if (component.areaCycle == ScreenAreas::cycle) ScreenAreas::all[component.area].isStale = true;
}

void InterfaceList::redrawOlder() {
    openInterfaces.each([](const OpenInterface& opened) {
        if (!load(opened.interfaceId) || !isOlder(components.at(opened.interfaceId))) return;
        const Ref<Component> parent = getComponent(opened.parentId);
        if (parent != nullptr) redraw(*parent);
    });
}

ServerActiveProperties InterfaceList::getServerActiveProperties(const Component& component) {
    const auto given = properties.find(((int64_t)component.id << 32) + component.childId);
    return given == properties.end() ? component.properties : given->second;
}

Text InterfaceList::getOp(const Component& component, int index) {
    if (!getServerActiveProperties(component).isButtonEnabled(index) && component.onOptionClick == nullptr) return nullptr;
    const bool isGiven = !component.ops.empty() && index < component.ops.length() && component.ops.at(index) != nullptr && component.ops.at(index).trim().length() > 0;
    if (isGiven) return component.ops.at(index);
    return Cheat::qaOpTest ? "Hidden-" + Text::number(index) : Text(nullptr);
}

void InterfaceList::checkId(int id) {
    if (id < 0 || id >= components.length()) throw BoundsError("no interface " + std::to_string(id));
}

void InterfaceList::open(int interfaceId, int parentId, int type) {
    checkId(interfaceId);
    openInterfaces.put(OpenInterface{parentId, interfaceId, type});
    InterfaceAnimation::restart(interfaceId);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    endPleaseWait();
    MiniMenu::removeInterfaces();
    if (parent != nullptr) InterfaceLayout::fitContents(*parent, false);
    runOnLoadScripts(interfaceId);
    runOpenedOrClosed();
}

void InterfaceList::close(OpenInterface opened, bool unloads) {
    const int parentId = opened.parentId, id = opened.interfaceId;
    openInterfaces.remove(parentId);
    if (unloads) unload(id);
    removeProperties(id);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    MiniMenu::removeInterfaces();
    runOpenedOrClosed();
}

void InterfaceList::closeAll() {
    unload(topLevelInterface);
    openInterfaces.each([](const OpenInterface& opened) { close(opened, true); });
    topLevelInterface = -1;
    openInterfaces.clear();
    reset();
}

void InterfaceList::runOnLoadScripts(int id) {
    if (id == -1 || !load(id)) return;
    const Components all = components.at(id);
    for (int i = 0; i < all.length(); i++) {
        const Ref<Component> component = all[i];
        if (component != nullptr && component->onLoad != nullptr) ScriptRunner::run(HookRequest(component, component->onLoad), 2000000);
    }
}

void InterfaceList::runScripts(Event event, int id) {
    if (load(id)) runScriptsOf(components.at(id), event);
}

void InterfaceList::endPleaseWait() {
    if (waitingComponent != nullptr) redraw(*waitingComponent);
    waitingComponent = nullptr;
}

} // namespace rt4
