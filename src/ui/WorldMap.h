#ifndef RT4_WORLDMAP_H
#define RT4_WORLDMAP_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class MapElement;
class Buffer;
class Component;
template <typename T> class LinkedList;
class Map;
class MapElementList;
class SoftwareSprite;
class Sprite;
class WorldMapFont;

class WorldMap {
public:
    static int randomLightOffset;  // initializer not ported
    static int randomHueOffset;  // initializer not ported
    static Ref<LinkedList<MapElement>> mapElements;
    static Ref<LinkedList<MapElement>> highlightedElements;
    static Ref<Map> currentMap;
    static int loadPercentage;
    static float zoom;
    static float targetZoom;
    static int originX;
    static int originY;
    static int length;
    static int width;
    static Array<int> overlayColors;
    static Ref<WorldMapFont> font26;
    static Ref<WorldMapFont> font30;
    static Ref<WorldMapFont> font22;
    static Ref<WorldMapFont> font19;
    static Ref<WorldMapFont> font17;
    static Ref<WorldMapFont> font14;
    static Ref<WorldMapFont> font12;
    static Ref<WorldMapFont> font11;
    static int viewX;
    static int panTargetY;
    static int panTargetX;
    static int viewY;
    static Ref<MapElementList> labels;
    static Array<Array<Array<int8_t>>> overlayIds;
    static Array<Array<Array<int8_t>>> wallData;
    static Array<Array<Array<int8_t>>> overlayShapes;
    static Array<Array<Array<int8_t>>> secondaryOverlayIds;
    static Array<Array<Array<int8_t>>> secondaryOverlayShapes;
    static Array<Array<Array<int>>> scenery;
    static Array<Array<Array<int>>> underlayColors;
    static Array<Array<Array<int>>> blendedUnderlayColors;
    static Ref<Component> component;
    static Text previousMapName;
    static Ref<Sprite> overviewSprite;
    static Ref<SoftwareSprite> renderBuffer;
    static int viewportX, viewportY;  // the corner of what is shown
    static int viewportWidth;
    static int viewportHeight;
    static int labelIterIndex;
    static int highlightPulseCount;
    static int highlightPulse;  // counts down from 20 in each
    static int highlightedMapFunction;

    static void load();
    static void clampViewPosition();
    static void readUnderlay(Ref<Buffer> data);
    static void readOverlay(Ref<Buffer> data);
    static void readOverlay2(Ref<Buffer> data);
    static void readLocs(Ref<Buffer> data);
    static void renderMapTiles(int dstY, int srcBottom, int srcTop, int srcRight, int dstX, int srcLeft, int scaleY, int scaleX);
    static void clear(bool saveName);
    static void setViewFromMousePosition(int compW, int mouseY, int mouseX, int compH);
    static void setViewY(int y);
    static void setViewX(int x);
    static int getTargetZoom();
    static void switchMap(Text name);
    static void setMapByName(Text name);
    static void setTargetZoom(int zoomLevel);
    static void reset();
    static void updateZoomAndScroll();
    static void restorePreviousMap();
    static void highlightMapElement(int mapFunction);
    static void panToLabelByPrefix(Text prefix);
    static Text getLabelTextByPrefix(Text prefix);
    static Ref<Map> getCurrentMap();
    static int getFirstVisibleLabel();
    static int getNextVisibleLabel();
    static void panToCoords(int coordX, int coordY);
    static void panToLabelByExactName(Text name);
    static int findLabelByExactName(Text name);
    static void fillOverlayShape(Array<int> pixels, int overlayColor, int x, int rotation, int underlayColor, int shape, int h, int w, int y, bool fillUnderlay);
    static void renderMapViewport(int dstRight, int dstTop, int srcRight, int srcBottom, int dstLeft, int srcTop, int dstBottom, int srcLeft);
    static void render(int dstX, int dstY, int dstW, int dstH);
    static void drawOverview(int x, int y, int width, int height);  // all of the map, small
    static void renderMapIcons(int dstRight, int dstLeft, int srcRight, int srcBottom, int dstBottom, int dstTop, int srcLeft, int srcTop);
    static void renderMapIconSprites(int dstLeft, int srcBottom, int srcRight, int scaleY, int srcLeft, int scaleX, int srcTop, int dstTop);
    static void loadOverlayColors(int hueJitter, int lightJitter);
    static int findLabelByPrefix(Text prefix);
    static void renderMapLabels(int dstLeft, int dstTop, int srcLeft, int dstRight, int srcBottom, int srcTop, int srcRight, int dstBottom);

    static void clinit();
};

} // namespace rt4

#endif
