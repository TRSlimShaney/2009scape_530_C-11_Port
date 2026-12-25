#ifndef RT4_CS1SCRIPTRUNNER_H
#define RT4_CS1SCRIPTRUNNER_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Component;

class Cs1ScriptRunner {
public:
    static constexpr int SCROLLBAR_TRACK_COLOR = 2301979;
    static constexpr int SCROLLBAR_THUMB_COLOR = 5063219;
    static constexpr int SCROLLBAR_THUMB_HIGHLIGHT_COLOR = 7759444;
    static constexpr int SCROLLBAR_THUMB_SHADOW_COLOR = 3353893;
    static constexpr int TOOLTIP_DISPLAY_DELAY = 50;
    static JArray<Ref<Component>> deferredDragComponents;
    static int deferredDragRenderY;
    static int deferredDragRenderX;
    static Ref<Component> dragParentComponent;
    static Ref<Component> draggedComponent;
    static bool isDragging;
    static int dragBoundsMinX;
    static int dragStartMouseY;
    static int tooltipRenderX;
    static Ref<Component> pleaseWaitComponent;
    static int gameSceneTooltipX;
    static int tooltipRenderY;
    static int cachedActiveSpriteId;
    static int cachedDefaultSpriteId;
    static int worldMapViewportX;
    static int worldMapViewportY;
    static int mapHighlightPulseCounter;
    static int dragStartMouseX;
    static int dragElapsedTicks;
    static bool isMenuOpen;

    static int run(int scriptIndex, Ref<Component> component);
    static Text interpolate(Ref<Component> component, Text text);
    static bool isTrue(Ref<Component> component);
    static void renderComponent(int clipLeft, int parentY, int parentX, JArray<Ref<Component>> components, int clipRight, int layer, int clipTop, int clipBottom, int parentRectangle);
    static void renderInterface(int interfaceId, int clipLeft, int clipRight, int parentX, int rectangle, int clipBottom, int clipTop, int parentY);
    static void renderTopLevelInterface();
    static void renderCompass(int x, int y, Ref<Component> component, int rectangle);
    static void renderScrollbar(int scrollY, int scrollMax, int x, int y, int height);
    static void applyClientCode(Ref<Component> component);
    static Text formatItemCount(int count);
    static void renderWorldMapOverview(int x, int height, int width, int y);
    static void startComponentDrag(int mouseY, int mouseX, Ref<Component> component);
    static Ref<Component> getDragParent(Ref<Component> component);
    static void updateComponentDrag();
};

} // namespace rt4

#endif
