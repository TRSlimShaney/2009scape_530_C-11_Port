#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class HookRequest;
class Component;
class ComponentPointer;
template <typename T> class HashTable;
class Js5;
template <typename T> class LinkedList;
class ServerActiveProperties;

class InterfaceList {
public:
    static Ref<LinkedList<HookRequest>> lowPriorityRequests;
    static Array<bool> rectangleRedraw;
    static Array<int> keyChars;
    static Array<int> keyCodes;
    static Ref<HashTable<ServerActiveProperties>> properties;
    static Array<int> rectangleX;
    static Array<int> rectangleY;
    static Array<int> rectangleWidth;
    static Array<int> rectangleHeight;
    static Array<bool> rectangleDirty;
    static Ref<LinkedList<HookRequest>> mediumPriorityRequests;
    static Ref<LinkedList<HookRequest>> highPriorityRequests;
    static Array<bool> rectangleDirtySnapshot;
    static int rectangles;
    static int topLevelInterface;
    static Ref<Js5> spriteProvider;
    static Ref<Js5> fontProvider;
    static Ref<Js5> interfaceProvider;
    static Ref<Js5> modelProvider;
    static Array<Array<Ref<Component>>> components;
    static Array<bool> interfaceLoaded;
    static int keyQueueSize;
    static int transmitTimer;
    static int miscTransmitAt;
    static Ref<HashTable<ComponentPointer>> openInterfaces;
    static Ref<Component> gameViewportComponent;
    static Ref<Component> clickedInventoryComponent;
    static Ref<Component> mouseOverInventoryInterface;
    static int clickedInventoryComponentY;
    static int menuWidth;
    static int menuHeight;
    static int menuY;
    static int clickedInventoryComponentCycle;
    static int clickedInventoryComponentX;
    static Ref<Component> hoveredComponent;
    static Ref<Component> tooltipComponent;  // it's over
    static int tooltipTimer;                 // up to InterfaceList::TOOLTIP_DELAY, when the tooltip shows
    static int menuX;
    static int mouseX, mouseY;  // where the interfaces take the mouse to be: of a click, that place
    static int scriptCursor;    // -1: scripts have chosen none
    static int mouseOverInventoryObjectIndex;
    static bool draggingClickedInventoryObject;
    static int currentRenderLoop;
    static constexpr int TOOLTIP_DELAY = 50;
    static Ref<Component> waitingComponent;  // a button that waits for the server
    static int worldMapGrabX, worldMapGrabY;  // where the mouse took hold of it
    static int worldMapDragStartX;
    static int worldMapDragStartY;
    static int worldMapDragState;
    static int scrollbarDragMargin;
    static bool scrollbarDragging;
    static int currentCursorId;
    static int clickOffsetX;
    static bool useStyledMenu;

    static void init(Ref<Js5> fontProvider, Ref<Js5> spriteProvider, Ref<Js5> interfaceProvider, Ref<Js5> modelProvider);
    static void unload(int interfaceId);
    static bool load(int interfaceId);
    static void reset();
    static void redrawActiveInterfaces();
    static void fullRedrawAllInterfaces();
    static Ref<Component> getComponent(int id);
    static Ref<ServerActiveProperties> getServerActiveProperties(Ref<Component> component);
    static void redraw(Ref<Component> component);
    static int addRectangle(int x, int y, int width, int height);  // of the screen, that is redrawn as one
    static Text getOp(Ref<Component> component, int opIndex);
    static Ref<Component> getComponent(int parentId, int childId);
    static void resetAnimations(int interfaceId);
    static void layoutTopLevel(bool forceResize);
    static void layoutInterface(int height, bool forceResize, int interfaceId, int width);
    static void layoutComponent(Ref<Component> component, bool forceResize);
    static void layoutComponents(int overlayerId, bool forceResize, int width, int height, Array<Ref<Component>> children);
    static void runOnLoadScripts(int interfaceId);
    static void closeInterface(bool shouldUnload, Ref<ComponentPointer> pointer);
    static Ref<ComponentPointer> openSub(int interfaceId, int parentId, int type);  // in a component of another
    static void endPleaseWait();  // of a button that was waiting for the server
    static void calculatePosition(Ref<Component> component, int parentH, int parentW);
    static void update(Ref<Component> component);
    static void calculateSize(int parentH, int parentW, Ref<Component> component, bool triggerResize);
    static Ref<Component> getParent(Ref<Component> component);
    static void redrawScreen(int x, int w, int y, int h);
    static void removeProperties(int interfaceId);
    static void runScripts(int scriptId, int interfaceId);
    static void runScriptsRecursive(Array<Ref<Component>> children, int scriptId);
    static void processSubInterface(int scrollY, int y, int scrollX, int h, int interfaceId, int x, int w);
    static void processComponents(Array<Ref<Component>> children, int overlayerId, int clipLeft, int clipTop, int clipRight, int clipBottom, int parentX, int parentY);
    static bool isInterfaceAction(int16_t actionCode);
    static void resetToLoginScreen(bool fullReset);
    static void redrawAll();
    static void forceRedrawScreen(int x, int y, int h, int w);
    static void updateLoginScreen();
    static Ref<Component> getDragRenderParent(Ref<Component> component);
    static bool isHidden(Ref<Component> component);
    static void handleScrollbar(int mouseY, int scrollbarH, Ref<Component> component, int mouseX, int barX, int barY, int scrollRange);
    static void updateAnimations(int interfaceId);
    static void updateAnimationsRecursive(int overlayerId, Array<Ref<Component>> children);
    static void setCursor(int cursorId);

    // Every cycle:
    static void readKeys();     // that were pressed since the last
    static void updateAll();    // finds out which scripts are to run
    static void runRequests();  // those scripts
    static void updateHover(const Ref<Component>& hoveredBefore, const Ref<Component>& tooltipBefore);
};

} // namespace rt4

#endif
