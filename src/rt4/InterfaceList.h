#ifndef RT4_INTERFACELIST_H
#define RT4_INTERFACELIST_H

#include "jvm/jvm.h"

namespace rt4 {

class Component;
class ComponentPointer;
class HashTable;
class JagString;
class Js5;
class LinkedList;
class ServerActiveProperties;

class InterfaceList : public jvm::JObject {
public:
    static jvm::Ref<LinkedList> lowPriorityRequests;
    static jvm::JArray<bool> rectangleRedraw;
    static jvm::JArray<int> keyChars;
    static jvm::JArray<int> keyCodes;
    static jvm::Ref<HashTable> properties;
    static jvm::JArray<int> rectangleX;
    static jvm::JArray<int> rectangleY;
    static jvm::JArray<int> rectangleWidth;
    static jvm::JArray<int> rectangleHeight;
    static jvm::JArray<bool> rectangleDirty;
    static jvm::Ref<JagString> HIDDEN_OPTION_PREFIX;
    static jvm::Ref<LinkedList> mediumPriorityRequests;
    static jvm::Ref<LinkedList> highPriorityRequests;
    static jvm::JArray<bool> rectangleDirtySnapshot;
    static int rectangles;
    static int topLevelInterface;
    static jvm::Ref<Js5> spriteProvider;
    static jvm::Ref<Js5> fontProvider;
    static jvm::Ref<Js5> interfaceProvider;
    static jvm::Ref<Js5> modelProvider;
    static jvm::JArray<jvm::JArray<jvm::Ref<Component> > > components;
    static jvm::JArray<bool> interfaceLoaded;
    static int keyQueueSize;
    static int transmitTimer;
    static int miscTransmitAt;
    static jvm::Ref<HashTable> openInterfaces;
    static jvm::Ref<Component> gameViewportComponent;
    static jvm::Ref<Component> clickedInventoryComponent;
    static jvm::Ref<Component> mouseOverInventoryInterface;
    static int clickedInventoryComponentY;
    static jvm::Ref<Component> dragTargetComponent;
    static int menuWidth;
    static int menuHeight;
    static int menuY;
    static int dragParentY;
    static int clickedInventoryComponentCycle;
    static int clickedInventoryComponentX;
    static jvm::Ref<Component> hoveredComponent;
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

    InterfaceList();
    virtual ~InterfaceList();

    static void init(jvm::Ref<Js5> fontProvider, jvm::Ref<Js5> spriteProvider, jvm::Ref<Js5> interfaceProvider, jvm::Ref<Js5> modelProvider);
    static void unload(int interfaceId);
    static bool load(int interfaceId);
    static void reset();
    static void redrawActiveInterfaces();
    static void fullRedrawAllInterfaces();
    static jvm::Ref<Component> getComponent(int id);
    static jvm::Ref<ServerActiveProperties> getServerActiveProperties(jvm::Ref<Component> component);
    static void redraw(jvm::Ref<Component> component);
    static jvm::Ref<JagString> getOp(jvm::Ref<Component> component, int opIndex);
    static jvm::Ref<Component> getComponent(int parentId, int childId);
    static void resetAnimations(int interfaceId);
    static void layoutTopLevel(bool forceResize);
    static void layoutInterface(int height, bool forceResize, int interfaceId, int width);
    static void layoutComponent(jvm::Ref<Component> component, bool forceResize);
    static void layoutComponents(int overlayerId, bool forceResize, int width, int height, jvm::JArray<jvm::Ref<Component> > children);
    static void runOnLoadScripts(int interfaceId);
    static void closeInterface(bool shouldUnload, jvm::Ref<ComponentPointer> pointer);
    static void calculatePosition(jvm::Ref<Component> component, int parentH, int parentW);
    static void update(jvm::Ref<Component> component);
    static void calculateSize(int parentH, int parentW, jvm::Ref<Component> component, bool triggerResize);
    static jvm::Ref<Component> getParent(jvm::Ref<Component> component);
    static void redrawScreen(int x, int w, int y, int h);
    static void removeProperties(int interfaceId);
    static void runScripts(int scriptId, int interfaceId);
    static void runScriptsRecursive(jvm::JArray<jvm::Ref<Component> > children, int scriptId);
    static void processSubInterface(int scrollY, int y, int scrollX, int h, int interfaceId, int x, int w);
    static void processComponents(jvm::JArray<jvm::Ref<Component> > children, int overlayerId, int clipLeft, int clipTop, int clipRight, int clipBottom, int parentX, int parentY);
    static bool isInterfaceAction(int16_t actionCode);
    static void resetToLoginScreen(bool fullReset);
    static void forceRedrawScreen(int x, int y, int h, int w);
    static void updateLoginScreen();
    static jvm::Ref<Component> getDragRenderParent(jvm::Ref<Component> component);
    static bool isHidden(jvm::Ref<Component> component);
    static void handleScrollbar(int mouseY, int scrollbarH, jvm::Ref<Component> component, int mouseX, int barX, int barY, int scrollRange);
    static void updateAnimations(int interfaceId);
    static void updateAnimationsRecursive(int overlayerId, jvm::JArray<jvm::Ref<Component> > children);
    static void setCursor(int cursorId);

    static void clinit();
};

} // namespace rt4

#endif
