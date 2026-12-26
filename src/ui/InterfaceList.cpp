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
#include "core/HashTable.h"
#include "core/HashTableIterator.h"
#include "script/HookRequest.h"
#include "script/ScriptRunner.h"
#include "ui/Cheat.h"
#include "ui/Component.h"
#include "ui/ComponentPointer.h"
#include "ui/InterfaceAnimation.h"
#include "ui/InterfaceLayout.h"
#include "ui/MiniMenu.h"
#include "ui/ScreenAreas.h"
#include "ui/SmaaMenu.h"

namespace rt4 {

namespace {

typedef Array<Ref<Component>> Components;

std::vector<bool> s_isLoaded;

Ref<Component> decode(int id, const Array<int8_t>& data) {
    const int NEWER = -1;
    const Ref<Component> component = makeRef<Component>();
    component->id = id;
    if (data[0] == NEWER) component->decodeNewer(*makeRef<Buffer>(data));
    else component->decodeOlder(*makeRef<Buffer>(data));
    return component;
}

bool isOlder(const Components& components) {
    for (const Ref<Component>& component : components) {
        if (component != nullptr) return !component->isNewer;
    }
    return false;
}

void removeProperties(int interfaceId) {
    HashTable<ServerActiveProperties>& all = *InterfaceList::properties;
    for (Ref<Node> node = all.head(); node != nullptr; node = all.next()) {
        if ((node->key >> 48 & 0xFFFF) == interfaceId) node->unlink();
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
        const Ref<Component> component = components[i];
        if (component == nullptr) continue;
        if (component->type == Component::LAYER) {
            if (component->children != nullptr) runScriptsOf(component->children, event);
            const Ref<ComponentPointer> opened = InterfaceList::openInterfaces->get(component->id);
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

Ref<Js5> InterfaceList::spriteProvider, InterfaceList::fontProvider, InterfaceList::interfaceProvider, InterfaceList::modelProvider;
UniqueArray<Components> InterfaceList::components;
Ref<HashTable<ServerActiveProperties>> InterfaceList::properties = makeRef<HashTable<ServerActiveProperties>>(512);
int InterfaceList::topLevelInterface = -1;
Ref<HashTable<ComponentPointer>> InterfaceList::openInterfaces = makeRef<HashTable<ComponentPointer>>(8);
Ref<Component> InterfaceList::gameViewportComponent, InterfaceList::waitingComponent;
int InterfaceList::transmitTimer = 1, InterfaceList::miscTransmitAt = 0;

void InterfaceList::init(const Ref<Js5>& fonts, const Ref<Js5>& sprites, const Ref<Js5>& interfaces, const Ref<Js5>& models) {
    fontProvider = fonts;
    spriteProvider = sprites;
    interfaceProvider = interfaces;
    modelProvider = models;
    reset();
}

void InterfaceList::reset() {
    components = UniqueArray<Components>(interfaceProvider->capacity());
    s_isLoaded.assign(interfaceProvider->capacity(), false);
}

bool InterfaceList::load(int id) {
    if (s_isLoaded.at(id)) return true;
    if (!interfaceProvider->isGroupReady(id)) return false;
    const int count = interfaceProvider->getGroupCapacity(id);
    if (count > 0) {
        if (components[id] == nullptr) components[id] = Components(count);
        for (int i = 0; i < count; i++) {
            if (components[id][i] != nullptr) continue;
            const Array<int8_t> data = interfaceProvider->fetchFile(id, i);
            if (data != nullptr) components[id][i] = decode(id << 16 | i, data);
        }
        SmaaMenu::addComponents(id);  // not in the original
    }
    s_isLoaded[id] = true;
    return true;
}

// The inventories stay: they have the items.
void InterfaceList::unload(int id) {
    if (id == -1 || !s_isLoaded.at(id)) return;
    interfaceProvider->discardUnpacked(id);
    if (components[id] == nullptr) return;
    bool isEmpty = true;
    for (Ref<Component>& component : components[id]) {
        if (component != nullptr && component->type == Component::INVENTORY) isEmpty = false;
        else component = nullptr;
    }
    if (isEmpty) components[id] = nullptr;
    s_isLoaded[id] = false;
}

Ref<Component> InterfaceList::getComponent(int id) {
    const int interface = id >> 16, index = id & 0xFFFF;
    if (interface < 0 || interface >= components.length()) return nullptr;
    const auto isThere = [&] { return components[interface] != nullptr && index < components[interface].length(); };
    try {
        if ((!isThere() || components[interface][index] == nullptr) && !load(interface)) return nullptr;
    } catch (const Error& ex) {
        reportError("interface " + std::to_string(interface), ex);
        return nullptr;
    }
    return isThere() ? components[interface][index] : Ref<Component>();
}

Ref<Component> InterfaceList::getComponent(int parentId, int childId) {
    const Ref<Component> parent = getComponent(parentId);
    if (childId == -1) return parent;
    const bool isThere = parent != nullptr && parent->children != nullptr && childId < parent->children.length();
    return isThere ? parent->children[childId] : Ref<Component>();
}

Ref<Component> InterfaceList::getParent(const Component& component) {
    if (component.layer != -1) return getComponent(component.layer);
    const Ref<HashTableIterator<ComponentPointer>> all = makeRef<HashTableIterator<ComponentPointer>>(openInterfaces);
    for (Ref<ComponentPointer> opened = all->first(); opened != nullptr; opened = all->next()) {
        if (opened->interfaceId == component.id >> 16) return getComponent((int)opened->key);
    }
    return nullptr;
}

bool InterfaceList::isHidden(const Component& component) {
    // With a cheat, all that does something is to be seen.
    if (Cheat::qaOpTest && (component.type == Component::LAYER || getServerActiveProperties(component)->events != 0)) return false;
    return component.hidden;
}

void InterfaceList::redraw(const Component& component) {
    if (component.areaCycle == ScreenAreas::cycle) ScreenAreas::all[component.area].isStale = true;
}

void InterfaceList::redrawOlder() {
    for (Ref<ComponentPointer> opened = openInterfaces->head(); opened != nullptr; opened = openInterfaces->next()) {
        if (!load(opened->interfaceId) || !isOlder(components[opened->interfaceId])) continue;
        const Ref<Component> parent = getComponent((int)opened->key);
        if (parent != nullptr) redraw(*parent);
    }
}

Ref<ServerActiveProperties> InterfaceList::getServerActiveProperties(const Component& component) {
    const Ref<ServerActiveProperties> given = properties->get(((int64_t)component.id << 32) + component.childId);
    return given == nullptr ? component.properties : given;
}

Text InterfaceList::getOp(const Component& component, int index) {
    if (!getServerActiveProperties(component)->isButtonEnabled(index) && component.onOptionClick == nullptr) return nullptr;
    const bool isGiven = !component.ops.empty() && index < component.ops.length() && component.ops[index] != nullptr && component.ops[index].trim().length() > 0;
    if (isGiven) return component.ops[index];
    return Cheat::qaOpTest ? "Hidden-" + Text::number(index) : Text(nullptr);
}

Ref<ComponentPointer> InterfaceList::open(int interfaceId, int parentId, int type) {
    const Ref<ComponentPointer> opened = makeRef<ComponentPointer>();
    opened->type = type;
    opened->interfaceId = interfaceId;
    openInterfaces->put(opened, parentId);
    InterfaceAnimation::restart(interfaceId);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    endPleaseWait();
    MiniMenu::removeInterfaces();
    if (parent != nullptr) InterfaceLayout::fitContents(*parent, false);
    runOnLoadScripts(interfaceId);
    runOpenedOrClosed();
    return opened;
}

void InterfaceList::close(const Ref<ComponentPointer>& opened, bool unloads) {
    const int parentId = (int)opened->key, id = opened->interfaceId;
    opened->unlink();
    if (unloads) unload(id);
    removeProperties(id);
    const Ref<Component> parent = getComponent(parentId);
    if (parent != nullptr) redraw(*parent);
    MiniMenu::removeInterfaces();
    runOpenedOrClosed();
}

void InterfaceList::closeAll() {
    unload(topLevelInterface);
    for (Ref<ComponentPointer> opened = openInterfaces->head(); opened != nullptr; opened = openInterfaces->next()) close(opened, true);
    topLevelInterface = -1;
    openInterfaces = makeRef<HashTable<ComponentPointer>>(8);
    reset();
}

void InterfaceList::runOnLoadScripts(int id) {
    if (id == -1 || !load(id)) return;
    const Components all = components[id];
    for (int i = 0; i < all.length(); i++) {
        const Ref<Component> component = all[i];
        if (component != nullptr && component->onLoad != nullptr) ScriptRunner::run(HookRequest(component, component->onLoad), 2000000);
    }
}

void InterfaceList::runScripts(Event event, int id) {
    if (load(id)) runScriptsOf(components[id], event);
}

void InterfaceList::endPleaseWait() {
    if (waitingComponent != nullptr) redraw(*waitingComponent);
    waitingComponent = nullptr;
}

} // namespace rt4
