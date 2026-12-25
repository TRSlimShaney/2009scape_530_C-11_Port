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
    static jvm::Ref<JagString> UNDERLAY;
    static jvm::Ref<JagString> LABELS;
    static jvm::Ref<JagString> OVERLAY;
    static jvm::Ref<JagString> OVERLAY2;
    static jvm::Ref<JagString> LOC;
    static int randomLightOffset;  // initializer not ported
    static int randomHueOffset;  // initializer not ported
    static jvm::Ref<LinkedList> mapElements;
    static jvm::Ref<JagString> EMPTY_STRING;
    static jvm::Ref<JagString> SPACE;
    static jvm::Ref<JagString> LINE_BREAK;
    static jvm::Ref<LinkedList> highlightedElements;
    static jvm::JArray<jvm::Ref<JagString> > labelLines;
    static jvm::Ref<Map> currentMap;
    static int loadPercentage;
    static float zoom;
    static float targetZoom;
    static int originX;
    static int originY;
    static int length;
    static int width;
    static jvm::JArray<int> overlayColors;
    static jvm::Ref<WorldMapFont> font26;
    static jvm::Ref<WorldMapFont> font30;
    static jvm::Ref<WorldMapFont> font22;
    static jvm::Ref<WorldMapFont> font19;
    static jvm::Ref<WorldMapFont> font17;
    static jvm::Ref<WorldMapFont> font14;
    static jvm::Ref<WorldMapFont> font12;
    static jvm::Ref<WorldMapFont> font11;
    static int viewX;
    static int panTargetY;
    static int panTargetX;
    static int viewY;
    static jvm::Ref<MapElementList> labels;
    static jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > overlayIds;
    static jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > wallData;
    static jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > overlayShapes;
    static jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > secondaryOverlayIds;
    static jvm::JArray<jvm::JArray<jvm::JArray<int8_t> > > secondaryOverlayShapes;
    static jvm::JArray<jvm::JArray<jvm::JArray<int> > > scenery;
    static jvm::JArray<jvm::JArray<jvm::JArray<int> > > underlayColors;
    static jvm::JArray<jvm::JArray<jvm::JArray<int> > > blendedUnderlayColors;
    static jvm::Ref<Component> component;
    static jvm::Ref<JagString> previousMapName;
    static jvm::Ref<Sprite> overviewSprite;
    static jvm::Ref<SoftwareSprite> renderBuffer;
    static int viewportWidth;
    static int viewportHeight;
    static int labelIterIndex;
    static int highlightPulseCount;
    static int highlightedMapFunction;

    WorldMap();
    virtual ~WorldMap();

    static void load();
    static void clampViewPosition();
    static void readUnderlay(jvm::Ref<Buffer> data);
    static void readOverlay(jvm::Ref<Buffer> data);
    static void readOverlay2(jvm::Ref<Buffer> data);
    static void readLocs(jvm::Ref<Buffer> data);
    static void renderMapTiles(int dstY, int srcBottom, int srcTop, int srcRight, int dstX, int srcLeft, int scaleY, int scaleX);
    static void clear(bool saveName);
    static void setViewFromMousePosition(int compW, int mouseY, int mouseX, int compH);
    static void setViewY(int y);
    static void setViewX(int x);
    static int getTargetZoom();
    static void switchMap(jvm::Ref<JagString> name);
    static void setMapByName(jvm::Ref<JagString> name);
    static void setTargetZoom(int zoomLevel);
    static void reset();
    static void updateZoomAndScroll();
    static void restorePreviousMap();
    static void highlightMapElement(int mapFunction);
    static void panToLabelByPrefix(jvm::Ref<JagString> prefix);
    static jvm::Ref<JagString> getLabelTextByPrefix(jvm::Ref<JagString> prefix);
    static jvm::Ref<Map> getCurrentMap();
    static int getFirstVisibleLabel();
    static int getNextVisibleLabel();
    static void panToCoords(int coordX, int coordY);
    static void panToLabelByExactName(jvm::Ref<JagString> name);
    static int findLabelByExactName(jvm::Ref<JagString> name);
    static void fillOverlayShape(jvm::JArray<int> pixels, int overlayColor, int x, int rotation, int underlayColor, int shape, int h, int w, int y, bool fillUnderlay);
    static void renderMapViewport(int dstRight, int dstTop, int srcRight, int srcBottom, int dstLeft, int srcTop, int dstBottom, int srcLeft);
    static void render(int dstX, int dstY, int dstW, int dstH);
    static void renderMapIcons(int dstRight, int dstLeft, int srcRight, int srcBottom, int dstBottom, int dstTop, int srcLeft, int srcTop);
    static void renderMapIconSprites(int dstLeft, int srcBottom, int srcRight, int scaleY, int srcLeft, int scaleX, int srcTop, int dstTop);
    static void loadOverlayColors(int hueJitter, int lightJitter);
    static int findLabelByPrefix(jvm::Ref<JagString> prefix);
    static void renderMapLabels(int dstLeft, int dstTop, int srcLeft, int dstRight, int srcBottom, int srcTop, int srcRight, int dstBottom);

    static void clinit();
};

} // namespace rt4

#endif
