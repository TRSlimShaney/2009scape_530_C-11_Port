#ifndef RT4_MINIMAP_H
#define RT4_MINIMAP_H

#include "jvm/jvm.h"

namespace rt4 {

class Component;
class JagString;
class LocType;
class MapMarker;
class SoftwareSprite;
class Sprite;

class MiniMap : public jvm::JObject {
public:
    static JArray<JArray<int>> tileShapeMasks;
    static JArray<JArray<int>> tileShapeRotations;
    static JArray<int> locId;
    static JArray<int> locX;
    static JArray<int> locY;
    static JArray<Ref<MapMarker>> hintMapMarkers;
    static Ref<JagString> HIDDEN_OPTION_TEXT;
    static Ref<SoftwareSprite> softwareSprite;
    static Ref<Sprite> sprite;
    static int locs;
    static int state;
    static int zoomOffset;
    static int compassAngleOffset;
    static int angleJitterStep;
    static int zoomJitterStep;
    static int jitterTimer;
    static int useCursor;
    static int examineCursor;
    static int selectedComponentId;

    MiniMap();
    virtual ~MiniMap();

    static void renderTile(JArray<int> pixels, int index, int plane, int tileX, int tileY);
    static bool renderMap(int plane);
    static void render(int mapAngle, int y, int x, Ref<Component> component);
    static void renderMapIcon(Ref<Component> component, Ref<Sprite> icon, int dx, int dy, int offsetY, int offsetX);
    static void renderHintMarker(int hintId, int offsetY, int offsetX, int dy, int dx, Ref<Component> component);
    static Ref<JagString> getTargetVerb(Ref<Component> component);
    static bool renderScenery(int tileX, Ref<LocType> locType, int tileY, int rotation);
    static void renderHeadHints(int viewWidth, int viewX, int viewHeight, int zoomFactor, int viewDepth, int viewY);
    static bool renderMapTileFeatures(int tileX, int fogColor, int tileY, int waterColor, int plane);

    static void clinit();
};

} // namespace rt4

#endif
