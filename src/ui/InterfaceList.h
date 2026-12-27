// The interfaces, each a list of components under its number, and which of them are open: one is all of
// the screen, others are in components of it. A component's number has the interface in its upper half.
#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include <memory>
#include <cstdint>
#include <unordered_map>

#include "config/ServerActiveProperties.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "ui/OpenInterfaces.h"

namespace rt4 {

class Client;
class Component;
class Js5;

class InterfaceList {
    Client& client_;

public:
    explicit InterfaceList(Client& client);
    ~InterfaceList();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only InterfaceList.cpp knows

    Borrowed<Js5> spriteProvider, fontProvider, interfaceProvider, modelProvider;
    void init(Js5& fonts, Js5& sprites, Js5& interfaces, Js5& models);

    UniqueArray<Array<Ref<Component>>> components;  // of each interface that is loaded
    bool load(int interfaceId);
    void unload(int interfaceId);
    void reset();

    Component& needComponent(int id);  // throws if there is none
    Ref<Component> getComponent(int id);
    Ref<Component> getComponent(int parentId, int childId);  // made by a script; -1: the parent
    Ref<Component> getParent(const Component& component);
    bool isHidden(const Component& component);
    void redraw(const Component& component);
    void redrawOlder();  // the open interfaces of the older kind, that don't know what they depend on

    // What the server allows for a component, by its number (upper half) and that as a child
    std::unordered_map<int64_t, ServerActiveProperties> properties;
    ServerActiveProperties getServerActiveProperties(const Component& component);
    Text getOp(const Component& component, int index);  // or null; also a script may give it one that isn't shown

    int topLevelInterface = -1;  // or -1
    OpenInterfaces openInterfaces;
    void checkId(int id);  // throws if there can be no such interface
    void open(int interfaceId, int parentId, int type);
    void close(OpenInterface opened, bool unloads);
    void closeAll();
    void runOnLoadScripts(int interfaceId);
    enum Event { DIALOG_ABORTED, OPENED_OR_CLOSED };
    void runScripts(Event event, int interfaceId);  // also of those opened in it

    Ref<Component> gameViewportComponent;  // the view of the game
    Ref<Component> waitingComponent;       // a button that waits for the server
    void endPleaseWait();

    // The cycle, that scripts compare with when something changed
    int transmitTimer = 1, miscTransmitAt = 0;
};

} // namespace rt4

#endif
