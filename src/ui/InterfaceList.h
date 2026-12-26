// The interfaces, each a list of components under its number, and which of them are open: one is all of
// the screen, others are in components of it. A component's number has the interface in its upper half.
#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include "core/Array.h"
#include "core/UniqueArray.h"
#include "core/Text.h"

namespace rt4 {

class Component;
class ComponentPointer;
template <typename T> class HashTable;
class Js5;
class ServerActiveProperties;

class InterfaceList {
public:
    static Ref<Js5> spriteProvider, fontProvider, interfaceProvider, modelProvider;
    static void init(const Ref<Js5>& fonts, const Ref<Js5>& sprites, const Ref<Js5>& interfaces, const Ref<Js5>& models);

    static UniqueArray<Array<Ref<Component>>> components;  // of each interface that is loaded
    static bool load(int interfaceId);
    static void unload(int interfaceId);
    static void reset();

    static Ref<Component> getComponent(int id);
    static Ref<Component> getComponent(int parentId, int childId);  // made by a script; -1: the parent
    static Ref<Component> getParent(const Component& component);
    static bool isHidden(const Component& component);
    static void redraw(const Component& component);
    static void redrawOlder();  // the open interfaces of the older kind, that don't know what they depend on

    // What the server allows for a component, by its number (upper half) and that as a child
    static Ref<HashTable<ServerActiveProperties>> properties;
    static Ref<ServerActiveProperties> getServerActiveProperties(const Component& component);
    static Text getOp(const Component& component, int index);  // or null; also a script may give it one that isn't shown

    static int topLevelInterface;  // or -1
    static Ref<HashTable<ComponentPointer>> openInterfaces;  // by the component they are in
    static Ref<ComponentPointer> open(int interfaceId, int parentId, int type);
    static void close(const Ref<ComponentPointer>& opened, bool unloads);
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
