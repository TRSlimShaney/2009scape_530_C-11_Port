#ifndef RT4_LIGHTINGMANAGER_H
#define RT4_LIGHTINGMANAGER_H

#include "jvm/jvm.h"

namespace rt4 {

class Light;
class Tile;

class LightingManager {
public:
    static Array<float> lightPositionTemp;
    static int lightCount;
    static Array<Ref<Light>> lights;
    static int visibleMaxY;
    static int visibleMaxX;
    static int visibleMinY;
    static int visibleMinX;
    static int minimapRenderedPlane;
    static Array<int> candidateLightIndices;
    static int cachedStartTileY;
    static int cachedEndTileY;
    static Array<bool> enabledLights;
    static Array<Array<Array<int>>> lightGrid;
    static Array<int> activeLightIndices;
    static int cachedPlane;
    static int planeCount;
    static int cachedStartTileX;
    static Array<bool> lightSlotRetained;
    static int cachedEndTileX;
    static int length;
    static int width;
    static Array<Array<int>> STATIC_LIGHT_OVERRIDES;

    static void updateLightsForWallPiece(int wallFlags, int cameraX, int cameraY, int cameraZ, int plane, int tileX, int tileY);
    static void addLight(Ref<Light> light);
    static bool matchesStaticLightOverride(int regionId, int x, int y, int plane);
    static void resetActiveLights();
    static void updateLightsForRegion(int cameraX, int cameraY, int cameraZ, int plane, int startTileX, int startTileY, int endTileX, int endTileY);
    static void initLightGrid();
    static void updateLightsForTile(int cameraX, int cameraY, int cameraZ, int plane, int tileX, int tileY);
    static void updateAllLightAnimations(int cycle, bool reset);
    static void buildLightGrid();
    static void disableLight(int i);
    static void pruneInactiveLights(int plane, int tileX1, int tileY1, int tileX2, int tileY2);
    static void destroy();
    static void initGlLightParameters();
    static void allocateLightArrays();
    static void renderLightMeshes(int plane, int cycle, Array<Array<Array<Ref<Tile>>>> tiles);
    static void enableGlLight(int slot, Ref<Light> light, int cameraX, int cameraY, int cameraZ);
    static void clearLightGrid();
};

} // namespace rt4

#endif
