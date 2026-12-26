#ifndef RT4_WORLDMAP_H
#define RT4_WORLDMAP_H

#include <memory>
#include <vector>

#include "config/MapLabel.h"
#include "core/Object.h"
#include "core/Text.h"
#include "ui/WorldMapFont.h"

namespace rt4 {

class Component;
struct MapInfo;
class Sprite;
class SoftwareSprite;
class WorldMapTiles;

// The map of the world: which one is shown, and what of it. Its tiles count from the top left.
class WorldMap {
public:
    static Ref<Component> component;  // that shows it, if it is open
    static const MapInfo* current;    // or null
    static int loadPercentage;        // of the current map; 100 once it can be shown

    static int originX, originY;  // the bottom left tile, in the world
    static int width, length;
    static int viewX, viewY;           // the tile in the middle
    static float zoom, targetZoom;     // twice the pixels in a tile
    static int panX, panY;             // where the view is going, or -1
    static int shownX, shownY, shownWidth, shownHeight;  // the tiles that were last drawn

    static std::vector<MapLabel> labels;
    static std::unique_ptr<WorldMapTiles> tiles;
    static WorldMapFonts fonts;

    // The icon that flashes: so many times, and how far it is with this one (from 20 down)
    static int highlightedIcon, highlightCount, highlightTime;

    static void open(const Text& group);  // its map; it loads as it is drawn
    static void clear(bool isComingBack);
    static void comeBack();  // to the map that clear(true) closed
    static void reset();     // and the game's map too

    static void update();  // zooms and pans a little further
    static void moveTo(int x, int y);
    static void moveToPlaceOnOverview(int x, int y, int width, int height);
    static void panTo(int x, int y);  // a tile of the world
    static int zoomPercent();
    static void setZoomPercent(int percent);
    static void highlight(int icon);

    // Which label, or -1
    static int findLabel(const Text& name);
    static int findLabelStartingWith(const Text& start);  // in capitals or not
    static int firstListedLabel();
    static int nextListedLabel();
    static void panToLabel(int label);  // if it isn't -1

    static void draw(int x, int y, int width, int height);
    static void drawOverview(int x, int y, int width, int height);  // all of the map, small

private:
    static Text s_closedMap;
    static Ref<Sprite> s_overview;
    static Ref<SoftwareSprite> s_picture;  // for OpenGL
    static int s_nextLabel;

    static void load();  // a step of it
    static void start();
    static void stopPanning();
    static void keepInside();
    static int highlightStrength();  // 0 to 10
};

} // namespace rt4

#endif
