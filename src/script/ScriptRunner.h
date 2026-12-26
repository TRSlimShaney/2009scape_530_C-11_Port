#ifndef RT4_SCRIPTRUNNER_H
#define RT4_SCRIPTRUNNER_H

#include "core/Text.h"
#include "jvm/jvm.h"
#include "jvm/JavaExternals.h"

namespace rt4 {

class Component;
class Entity;
class HookRequest;
class PathingEntity;
class Tile;

class ScriptRunner : public Object {
public:
    static int16_t nearZoom;
    static int16_t farZoom;
    static int16_t minZoom;
    static int16_t maxZoom;
    static int viewportWidth;
    static int viewportHeight;
    static int viewportTop;
    static int viewportLeft;
    static int viewportZoom;
    static int16_t maxFov;
    static int16_t minFov;
    static int renderCycle;
    static bool loadingScene;
    static int scriptCursorId;
    static int16_t minViewDistance;
    static bool glSceneNeedsRender;
    static int screenY;
    static int16_t maxViewDistance;
    static int screenX;
    static int interfaceMouseY;
    static int interfaceMouseX;

    ScriptRunner();
    virtual ~ScriptRunner();

    static void calculateViewportBounds(int width, int top, int height, int left, bool fillBackground);
    static void renderGameScene(int height, bool minimapOnly, int left, int width, int top);
    static void drawOverheads(int top, int width, int left, int zoomH, int height, int zoomV);
    static void setOverheadScreenCoordinateOffsets(int halfHeight, int zoomH, Ref<PathingEntity> entity, int zoomV, int overheadHeight, int halfWidth);
    static void projectToScreen(int halfWidth, int zoomH, int yFine, int projHeight, int halfHeight, int xFine, int zoomV);
    static void layoutMiniMenu();

    // Runs a script. What goes wrong is reported, and ends it.
    static void run(const Ref<HookRequest>& request, int mostInstructions = 200000);
};

} // namespace rt4

#endif
