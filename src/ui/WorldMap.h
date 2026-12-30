#ifndef RT4_WORLDMAP_H
#define RT4_WORLDMAP_H

#include <memory>
#include <vector>

#include "config/MapLabel.h"
#include "core/Object.h"
#include "core/Text.h"
#include "ui/WorldMapFont.h"

namespace rt4 {

class ByteReader;
class Client;
class Component;
class Js5GroupReader;
struct MapInfo;
class Sprite;
class SoftwareSprite;
class WorldMapTiles;

// The map of the world: which one is shown, and what of it. Its tiles count from the top left.
class WorldMap {
    Client& client_;


public:
    explicit WorldMap(Client& client);
    ~WorldMap();

    int groundLightness = 0, groundHue = 0;  // the tint

    Ref<Component> component;  // that shows it, if it is open
    const MapInfo* current = nullptr;  // or null
    int loadPercentage = 0;        // of the current map; 100 once it can be shown

    int originX = 0, originY = 0;  // the bottom left tile, in the world
    int width = 0, length = 0;
    int viewX = 0, viewY = 0;           // the tile in the middle
    float zoom = 0, targetZoom = 0;     // twice the pixels in a tile
    int panX = -1, panY = -1;             // where the view is going, or -1
    int shownX = 0, shownY = 0, shownWidth = 0, shownHeight = 0;  // the tiles that were last drawn

    std::vector<MapLabel> labels;
    std::unique_ptr<WorldMapTiles> tiles;
    WorldMapFonts fonts;

    // The icon that flashes: so many times, and how far it is with this one (from 20 down)
    int highlightedIcon = 0, highlightCount = 0, highlightTime = 0;

    void open(const Text& group);  // its map; it loads as it is drawn
    void clear(bool isComingBack);
    void comeBack();  // to the map that clear(true) closed
    void reset();     // and the game's map too

    void update();  // zooms and pans a little further
    void moveTo(int x, int y);
    void moveToPlaceOnOverview(int x, int y, int width, int height);
    void panTo(int x, int y);  // a tile of the world
    int zoomPercent();
    void setZoomPercent(int percent);
    void highlight(int icon);

    // Which label, or -1
    int findLabel(const Text& name);
    int findLabelStartingWith(const Text& start);  // in capitals or not
    int firstListedLabel();
    int nextListedLabel();
    void panToLabel(int label);  // if it isn't -1

    void draw(int x, int y, int width, int height);
    void drawOverview(int x, int y, int width, int height);  // all of the map, small

private:
    Text s_closedMap;
    Ref<Sprite> s_overview;
    Ref<SoftwareSprite> s_picture;  // for OpenGL
    int s_nextLabel = 0;
    std::unique_ptr<Js5GroupReader> s_files;  // of the current map while it loads, or null if they are unpacked at once

    void load();  // a step of it
    void start();
    void read(const char* file, void (*use)(WorldMapTiles& tiles, ByteReader& data));
    void stopPanning();
    void keepInside();
    int highlightStrength();  // 0 to 10
};

} // namespace rt4

#endif
