#ifndef RT4_WORLDMAP_H
#define RT4_WORLDMAP_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class Component;
class JagString;
class LinkedList;
class Map;
class MapElementList;
class SoftwareSprite;
class Sprite;
class WorldMapFont;

class WorldMap : public jvm::JObject {
public:
    static Ref<JagString> UNDERLAY;
    static Ref<JagString> LABELS;
    static Ref<JagString> OVERLAY;
    static Ref<JagString> OVERLAY2;
    static Ref<JagString> LOC;
    static int randomLightOffset;  // initializer not ported
    static int randomHueOffset;  // initializer not ported
    static Ref<LinkedList> mapElements;
    static Ref<JagString> EMPTY_STRING;
    static Ref<JagString> SPACE;
    static Ref<JagString> LINE_BREAK;
    static Ref<LinkedList> highlightedElements;
    static JArray<Ref<JagString>> labelLines;
    static Ref<Map> currentMap;
    static int loadPercentage;
    static float zoom;
    static float targetZoom;
    static int originX;
    static int originY;
    static int length;
    static int width;
    static JArray<int> overlayColors;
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
    static JArray<JArray<JArray<int8_t>>> overlayIds;
    static JArray<JArray<JArray<int8_t>>> wallData;
    static JArray<JArray<JArray<int8_t>>> overlayShapes;
    static JArray<JArray<JArray<int8_t>>> secondaryOverlayIds;
    static JArray<JArray<JArray<int8_t>>> secondaryOverlayShapes;
    static JArray<JArray<JArray<int>>> scenery;
    static JArray<JArray<JArray<int>>> underlayColors;
    static JArray<JArray<JArray<int>>> blendedUnderlayColors;
    static Ref<Component> component;
    static Ref<JagString> previousMapName;
    static Ref<Sprite> overviewSprite;
    static Ref<SoftwareSprite> renderBuffer;
    static int viewportWidth;
    static int viewportHeight;
    static int labelIterIndex;
    static int highlightPulseCount;
    static int highlightedMapFunction;

    WorldMap();
    virtual ~WorldMap();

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
    static void switchMap(Ref<JagString> name);
    static void setMapByName(Ref<JagString> name);
    static void setTargetZoom(int zoomLevel);
    static void reset();
    static void updateZoomAndScroll();
    static void restorePreviousMap();
    static void highlightMapElement(int mapFunction);
    static void panToLabelByPrefix(Ref<JagString> prefix);
    static Ref<JagString> getLabelTextByPrefix(Ref<JagString> prefix);
    static Ref<Map> getCurrentMap();
    static int getFirstVisibleLabel();
    static int getNextVisibleLabel();
    static void panToCoords(int coordX, int coordY);
    static void panToLabelByExactName(Ref<JagString> name);
    static int findLabelByExactName(Ref<JagString> name);
    static void fillOverlayShape(JArray<int> pixels, int overlayColor, int x, int rotation, int underlayColor, int shape, int h, int w, int y, bool fillUnderlay);
    static void renderMapViewport(int dstRight, int dstTop, int srcRight, int srcBottom, int dstLeft, int srcTop, int dstBottom, int srcLeft);
    static void render(int dstX, int dstY, int dstW, int dstH);
    static void renderMapIcons(int dstRight, int dstLeft, int srcRight, int srcBottom, int dstBottom, int dstTop, int srcLeft, int srcTop);
    static void renderMapIconSprites(int dstLeft, int srcBottom, int srcRight, int scaleY, int srcLeft, int scaleX, int srcTop, int dstTop);
    static void loadOverlayColors(int hueJitter, int lightJitter);
    static int findLabelByPrefix(Ref<JagString> prefix);
    static void renderMapLabels(int dstLeft, int dstTop, int srcLeft, int dstRight, int srcBottom, int srcTop, int srcRight, int dstBottom);

    static void clinit();
};

} // namespace rt4

#endif
