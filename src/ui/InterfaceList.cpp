#include "ui/ConsoleMenus.h"
#include "ui/InterfaceList.h"

#include "ui/LayerParts.h"

#include "client/Client.h"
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
#include "ui/TitleScreen.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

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

void removeProperties(Client& client, int interfaceId) {
    auto& all = client.interfaces.properties;
    for (auto at = all.begin(); at != all.end();) {
        if ((at->first >> 48 & 0xFFFF) == interfaceId) at = all.erase(at);
        else ++at;
    }
}

void run(Client& client, const Ref<Component>& component, const ScriptCall& script) {
    if (script != nullptr) ScriptRunner::run(client, HookRequest(component, script));
}

// Whether it was made by a script, and was removed by one
bool isRemoved(Client& client, const Component& c) {
    return c.childId >= 0 && client.interfaces.getComponent(c.id, c.childId).get() != &c;
}

// The scripts may close the interface, so it needs a list of its own.
void runScriptsOf(Client& client, const Components components, InterfaceList::Event event) {
    for (int i = 0; i < components.length(); i++) {
        const Ref<Component> component = components.at(i);
        if (component == nullptr) continue;
        if (component->type == Component::LAYER) {
            if (component->children != nullptr) runScriptsOf(client, component->children, event);
            const OpenInterface* const opened = client.interfaces.openInterfaces.get(component->id);
            if (opened != nullptr) client.interfaces.runScripts(event, opened->interfaceId);
        }
        if (event == InterfaceList::DIALOG_ABORTED) run(client, component, component->scripts.get(ScriptCalls::DIALOG_ABORT));
        else if (component->scripts.has(ScriptCalls::WIDGETS_OPEN_CLOSE) && !isRemoved(client, *component)) run(client, component, component->scripts.get(ScriptCalls::WIDGETS_OPEN_CLOSE));
    }
}

void runOpenedOrClosed(Client& client) {
    if (client.interfaces.topLevelInterface != -1) client.interfaces.runScripts(InterfaceList::OPENED_OR_CLOSED, client.interfaces.topLevelInterface);
}

} // namespace

void InterfaceList::init(Js5& fonts, Js5& sprites, Js5& interfaces, Js5& models) {
    fontProvider = fonts;
    spriteProvider = sprites;
    interfaceProvider = interfaces;
    modelProvider = models;
    reset();
}

struct InterfaceList::Hidden {
    UniqueArray<bool> isLoaded;
};

namespace {

typedef InterfaceList::Hidden Hidden;

} // namespace

InterfaceList::InterfaceList(Client& client) : client_(client), hidden(new Hidden()) {}
InterfaceList::~InterfaceList() = default;

void InterfaceList::reset() {
    Hidden& my = *hidden;
    components = UniqueArray<Components>(interfaceProvider->capacity());
    my.isLoaded = UniqueArray<bool>(interfaceProvider->capacity());
}

bool InterfaceList::load(int id) {
    Hidden& my = *hidden;
    if (my.isLoaded.at(id)) return true;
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
        client_.smaaMenu.addComponents(id);  // not in the original
        ConsoleMenus::fit(client_, id);
        LayerParts::link(components.at(id));
    }
    my.isLoaded.at(id) = true;
    return true;
}

// The inventories stay: they have the items.
void InterfaceList::unload(int id) {
    Hidden& my = *hidden;
    if (id < 0 || id >= my.isLoaded.length() || !my.isLoaded[id]) return;
    interfaceProvider->discardUnpacked(id);
    if (components.at(id) == nullptr) return;
    bool isEmpty = true;
    for (Ref<Component>& component : components.at(id)) {
        if (component != nullptr && component->type == Component::INVENTORY) isEmpty = false;
        else component = nullptr;
    }
    if (isEmpty) components.at(id) = nullptr;
    my.isLoaded.at(id) = false;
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
    if (client_.cheats.qaOpTest && (component.type == Component::LAYER || getServerActiveProperties(component).events != 0)) return false;
    return component.hidden || client_.titleScreen.hides(component);
}

void InterfaceList::redraw(const Component& component) {
    if (component.areaCycle == client_.screenAreas.cycle) client_.screenAreas.all[component.area].isStale = true;
}

void InterfaceList::redrawOlder() {
    openInterfaces.each([this](const OpenInterface& opened) {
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
    if (!getServerActiveProperties(component).isButtonEnabled(index) && !component.scripts.has(ScriptCalls::OPTION_CLICK)) return nullptr;
    const bool isGiven = !component.ops.empty() && index < component.ops.length() && component.ops.at(index) != nullptr && component.ops.at(index).trim().length() > 0;
    if (isGiven) return component.ops.at(index);
    return client_.cheats.qaOpTest ? "Hidden-" + Text::number(index) : Text(nullptr);
}

void InterfaceList::checkId(int id) {
    if (id < 0 || id >= components.length()) throw BoundsError("no interface " + std::to_string(id));
}

void InterfaceList::open(int interfaceId, int parentId, int type) {
    checkId(interfaceId);
    openInterfaces.put(OpenInterface{parentId, interfaceId, type});
    InterfaceAnimation::restart(client_, interfaceId);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    endPleaseWait();
    client_.miniMenu.removeInterfaces();
    if (parent != nullptr) InterfaceLayout::fitContents(client_, *parent, false);
    runOnLoadScripts(interfaceId);
    runOpenedOrClosed(client_);
}

void InterfaceList::close(OpenInterface opened, bool unloads) {
    const int parentId = opened.parentId, id = opened.interfaceId;
    openInterfaces.remove(parentId);
    if (unloads) unload(id);
    removeProperties(client_, id);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    client_.miniMenu.removeInterfaces();
    runOpenedOrClosed(client_);
}

void InterfaceList::closeAll() {
    unload(topLevelInterface);
    openInterfaces.each([this](const OpenInterface& opened) { close(opened, true); });
    topLevelInterface = -1;
    openInterfaces.clear();
    reset();
}

void InterfaceList::runOnLoadScripts(int id) {
    if (id == -1 || !load(id)) return;
    const Components all = components.at(id);
    for (int i = 0; i < all.length(); i++) {
        const Ref<Component> component = all[i];
        if (component != nullptr && component->scripts.has(ScriptCalls::LOAD)) ScriptRunner::run(client_, HookRequest(component, component->scripts.get(ScriptCalls::LOAD)), 2000000);
    }
}

void InterfaceList::runScripts(Event event, int id) {
    if (load(id)) runScriptsOf(client_, components.at(id), event);
}

void InterfaceList::endPleaseWait() {
    if (waitingComponent != nullptr) redraw(*waitingComponent);
    waitingComponent = nullptr;
}

} // namespace rt4
