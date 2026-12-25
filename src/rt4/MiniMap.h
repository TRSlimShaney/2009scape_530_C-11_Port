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
    static jvm::JArray<jvm::JArray<int> > tileShapeMasks;
    static jvm::JArray<jvm::JArray<int> > tileShapeRotations;
    static jvm::JArray<int> locId;
    static jvm::JArray<int> locX;
    static jvm::JArray<int> locY;
    static jvm::JArray<jvm::Ref<MapMarker> > hintMapMarkers;
    static jvm::Ref<JagString> HIDDEN_OPTION_TEXT;
    static jvm::Ref<SoftwareSprite> softwareSprite;
    static jvm::Ref<Sprite> sprite;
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

    static void renderTile(jvm::JArray<int> pixels, int index, int plane, int tileX, int tileY);
    static bool renderMap(int plane);
    static void render(int mapAngle, int y, int x, jvm::Ref<Component> component);
    static void renderMapIcon(jvm::Ref<Component> component, jvm::Ref<Sprite> icon, int dx, int dy, int offsetY, int offsetX);
    static void renderHintMarker(int hintId, int offsetY, int offsetX, int dy, int dx, jvm::Ref<Component> component);
    static jvm::Ref<JagString> getTargetVerb(jvm::Ref<Component> component);
    static bool renderScenery(int tileX, jvm::Ref<LocType> locType, int tileY, int rotation);
    static void renderHeadHints(int viewWidth, int viewX, int viewHeight, int zoomFactor, int viewDepth, int viewY);
    static bool renderMapTileFeatures(int tileX, int fogColor, int tileY, int waterColor, int plane);

    static void clinit();
};

} // namespace rt4

#endif
