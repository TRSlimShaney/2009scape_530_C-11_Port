#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class HookRequest;
class Component;
class ComponentPointer;
template <typename T> class HashTable;
class JagString;
class Js5;
template <typename T> class LinkedList;
class ServerActiveProperties;

class InterfaceList {
public:
    static Ref<LinkedList<HookRequest>> lowPriorityRequests;
    static JArray<bool> rectangleRedraw;
    static JArray<int> keyChars;
    static JArray<int> keyCodes;
    static Ref<HashTable<ServerActiveProperties>> properties;
    static JArray<int> rectangleX;
    static JArray<int> rectangleY;
    static JArray<int> rectangleWidth;
    static JArray<int> rectangleHeight;
    static JArray<bool> rectangleDirty;
    static Ref<JagString> HIDDEN_OPTION_PREFIX;
    static Ref<LinkedList<HookRequest>> mediumPriorityRequests;
    static Ref<LinkedList<HookRequest>> highPriorityRequests;
    static JArray<bool> rectangleDirtySnapshot;
    static int rectangles;
    static int topLevelInterface;
    static Ref<Js5> spriteProvider;
    static Ref<Js5> fontProvider;
    static Ref<Js5> interfaceProvider;
    static Ref<Js5> modelProvider;
    static JArray<JArray<Ref<Component>>> components;
    static JArray<bool> interfaceLoaded;
    static int keyQueueSize;
    static int transmitTimer;
    static int miscTransmitAt;
    static Ref<HashTable<ComponentPointer>> openInterfaces;
    static Ref<Component> gameViewportComponent;
    static Ref<Component> clickedInventoryComponent;
    static Ref<Component> mouseOverInventoryInterface;
    static int clickedInventoryComponentY;
    static Ref<Component> dragTargetComponent;
    static int menuWidth;
    static int menuHeight;
    static int menuY;
    static int dragParentY;
    static int clickedInventoryComponentCycle;
    static int clickedInventoryComponentX;
    static Ref<Component> hoveredComponent;
    static int menuX;
    static bool dragParentFound;
    static int mouseOverInventoryObjectIndex;
    static bool draggingClickedInventoryObject;
    static int viewportX;
    static int currentRenderLoop;
    static int worldMapDragStartX;
    static int worldMapDragStartY;
    static int dragSourceY;
    static int worldMapDragState;
    static int dragSourceX;
    static int scrollbarDragMargin;
    static bool scrollbarDragging;
    static bool dragSourceFound;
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
    static Ref<JagString> getOp(Ref<Component> component, int opIndex);
    static Ref<Component> getComponent(int parentId, int childId);
    static void resetAnimations(int interfaceId);
    static void layoutTopLevel(bool forceResize);
    static void layoutInterface(int height, bool forceResize, int interfaceId, int width);
    static void layoutComponent(Ref<Component> component, bool forceResize);
    static void layoutComponents(int overlayerId, bool forceResize, int width, int height, JArray<Ref<Component>> children);
    static void runOnLoadScripts(int interfaceId);
    static void closeInterface(bool shouldUnload, Ref<ComponentPointer> pointer);
    static void calculatePosition(Ref<Component> component, int parentH, int parentW);
    static void update(Ref<Component> component);
    static void calculateSize(int parentH, int parentW, Ref<Component> component, bool triggerResize);
    static Ref<Component> getParent(Ref<Component> component);
    static void redrawScreen(int x, int w, int y, int h);
    static void removeProperties(int interfaceId);
    static void runScripts(int scriptId, int interfaceId);
    static void runScriptsRecursive(JArray<Ref<Component>> children, int scriptId);
    static void processSubInterface(int scrollY, int y, int scrollX, int h, int interfaceId, int x, int w);
    static void processComponents(JArray<Ref<Component>> children, int overlayerId, int clipLeft, int clipTop, int clipRight, int clipBottom, int parentX, int parentY);
    static bool isInterfaceAction(int16_t actionCode);
    static void resetToLoginScreen(bool fullReset);
    static void forceRedrawScreen(int x, int y, int h, int w);
    static void updateLoginScreen();
    static Ref<Component> getDragRenderParent(Ref<Component> component);
    static bool isHidden(Ref<Component> component);
    static void handleScrollbar(int mouseY, int scrollbarH, Ref<Component> component, int mouseX, int barX, int barY, int scrollRange);
    static void updateAnimations(int interfaceId);
    static void updateAnimationsRecursive(int overlayerId, JArray<Ref<Component>> children);
    static void setCursor(int cursorId);

    static void clinit();
};

} // namespace rt4

#endif
