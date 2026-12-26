#ifndef RT4_MINIMAP_H
#define RT4_MINIMAP_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Component;
class LocType;
class MapMarker;
class SoftwareSprite;
class Sprite;

class MiniMap {
public:
    static int flagX, flagY;  // the tile the player walks to; none if flagX is 0
    static int renderedLevel;  // or -1
    static Array<Array<int>> tileShapeMasks;
    static Array<Array<int>> tileShapeRotations;
    static Array<int> locId;
    static Array<int> locX;
    static Array<int> locY;
    static Array<Ref<MapMarker>> hintMapMarkers;
    static Ref<SoftwareSprite> softwareSprite;
    static Ref<Sprite> sprite;
    static int locs;
    static int state;
    static int zoomOffset;
    static int compassAngleOffset;
    static int angleJitterStep;
    static int zoomJitterStep;

    static void reset();  // for a new player
    static void drift();  // turns and zooms it a little, now and then
    static int useCursor;
    static int examineCursor;
    static int selectedComponentId;

    static void renderTile(const Array<int>& pixels, int index, int plane, int tileX, int tileY);
    static bool renderMap(int plane);
    static void render(int mapAngle, int y, int x, Ref<Component> component);
    static void renderMapIcon(Ref<Component> component, Ref<Sprite> icon, int dx, int dy, int offsetY, int offsetX);
    static void renderHintMarker(int hintId, int offsetY, int offsetX, int dy, int dx, Ref<Component> component);
    static void addMenuEntries(const Component& component, int mouseX, int mouseY);  // to walk to that point of it
    static void drawCompass(Component& component, int x, int y);
    static Text getTargetVerb(Ref<Component> component);
    static bool renderScenery(int tileX, Ref<LocType> locType, int tileY, int rotation);
    static bool renderMapTileFeatures(int tileX, int fogColor, int tileY, int waterColor, int plane);
};

} // namespace rt4

#endif
