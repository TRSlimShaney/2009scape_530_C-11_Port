#ifndef RT4_CS1SCRIPTRUNNER_H
#define RT4_CS1SCRIPTRUNNER_H

#include "jvm/jvm.h"

namespace rt4 {

class Component;
class JagString;

class Cs1ScriptRunner : public jvm::JObject {
public:
    static jvm::Ref<JagString> CS1_PLACEHOLDER_1;
    static jvm::Ref<JagString> CS1_PLACEHOLDER_2;
    static jvm::Ref<JagString> CS1_PLACEHOLDER_3;
    static jvm::Ref<JagString> CS1_PLACEHOLDER_4;
    static jvm::Ref<JagString> CS1_PLACEHOLDER_5;
    static jvm::Ref<JagString> CS1_PLACEHOLDER_DNS;
    static jvm::Ref<JagString> CACHE_STAT_SEPARATOR;
    static jvm::Ref<JagString> CACHE_STAT_SUFFIX;
    static constexpr int SCROLLBAR_TRACK_COLOR = 2301979;
    static constexpr int SCROLLBAR_THUMB_COLOR = 5063219;
    static constexpr int SCROLLBAR_THUMB_HIGHLIGHT_COLOR = 7759444;
    static constexpr int SCROLLBAR_THUMB_SHADOW_COLOR = 3353893;
    static constexpr int TOOLTIP_DISPLAY_DELAY = 50;
    static jvm::JArray<jvm::Ref<Component> > deferredDragComponents;
    static int deferredDragRenderY;
    static int deferredDragRenderX;
    static jvm::Ref<Component> dragParentComponent;
    static jvm::Ref<Component> draggedComponent;
    static bool isDragging;
    static int dragBoundsMinX;
    static int dragStartMouseY;
    static int tooltipRenderX;
    static jvm::Ref<Component> pleaseWaitComponent;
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

    Cs1ScriptRunner();
    virtual ~Cs1ScriptRunner();

    static int run(int scriptIndex, jvm::Ref<Component> component);
    static jvm::Ref<JagString> interpolate(jvm::Ref<Component> component, jvm::Ref<JagString> text);
    static bool isTrue(jvm::Ref<Component> component);
    static void renderComponent(int clipLeft, int parentY, int parentX, jvm::JArray<jvm::Ref<Component> > components, int clipRight, int layer, int clipTop, int clipBottom, int parentRectangle);
    static void renderInterface(int interfaceId, int clipLeft, int clipRight, int parentX, int rectangle, int clipBottom, int clipTop, int parentY);
    static void renderTopLevelInterface();
    static void renderCompass(int x, int y, jvm::Ref<Component> component, int rectangle);
    static void renderScrollbar(int scrollY, int scrollMax, int x, int y, int height);
    static void applyClientCode(jvm::Ref<Component> component);
    static jvm::Ref<JagString> formatItemCount(int count);
    static void renderWorldMapOverview(int x, int height, int width, int y);
    static void startComponentDrag(int mouseY, int mouseX, jvm::Ref<Component> component);
    static jvm::Ref<Component> getDragParent(jvm::Ref<Component> component);
    static void updateComponentDrag();

    static void clinit();
};

} // namespace rt4

#endif
