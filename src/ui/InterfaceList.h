// The interfaces, each a list of components under its number, and which of them are open: one is all of
// the screen, others are in components of it. A component's number has the interface in its upper half.
#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include <cstdint>
#include <unordered_map>

#include "config/ServerActiveProperties.h"
#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"
#include "ui/OpenInterfaces.h"

namespace rt4 {

class Component;
class Js5;

class InterfaceList {
public:
    static Borrowed<Js5> spriteProvider, fontProvider, interfaceProvider, modelProvider;
    static void init(Js5& fonts, Js5& sprites, Js5& interfaces, Js5& models);

    static UniqueArray<Array<Ref<Component>>> components;  // of each interface that is loaded
    static bool load(int interfaceId);
    static void unload(int interfaceId);
    static void reset();

    static Component& needComponent(int id);  // throws if there is none
    static Ref<Component> getComponent(int id);
    static Ref<Component> getComponent(int parentId, int childId);  // made by a script; -1: the parent
    static Ref<Component> getParent(const Component& component);
    static bool isHidden(const Component& component);
    static void redraw(const Component& component);
    static void redrawOlder();  // the open interfaces of the older kind, that don't know what they depend on

    // What the server allows for a component, by its number (upper half) and that as a child
    static std::unordered_map<int64_t, ServerActiveProperties> properties;
    static ServerActiveProperties getServerActiveProperties(const Component& component);
    static Text getOp(const Component& component, int index);  // or null; also a script may give it one that isn't shown

    static int topLevelInterface;  // or -1
    static OpenInterfaces openInterfaces;
    static void checkId(int id);  // throws if there can be no such interface
    static void open(int interfaceId, int parentId, int type);
    static void close(OpenInterface opened, bool unloads);
    static void closeAll();
    static void runOnLoadScripts(int interfaceId);
    enum Event { DIALOG_ABORTED, OPENED_OR_CLOSED };
    static void runScripts(Event event, int interfaceId);  // also of those opened in it

    static Ref<Component> gameViewportComponent;  // the view of the game
    static Ref<Component> waitingComponent;       // a button that waits for the server
    static void endPleaseWait();

    // The cycle, that scripts compare with when something changed
    static int transmitTimer, miscTransmitAt;
};

} // namespace rt4

#endif
