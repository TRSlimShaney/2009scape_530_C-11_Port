#ifndef RT4_MAPLOADER_H
#define RT4_MAPLOADER_H

#include <cstdint>
#include <vector>

#include "config/MapLabel.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Terrain;

// Loads the map around the player when the server or the login screen moves there. The map's files are of
// regions of 64x64 tiles; zones are 8x8 tiles.
class MapLoader {
public:
    typedef FixedArray<int, 4> Key;  // to an encrypted file
    struct File {
        int group = -1;  // in the archive of maps, or -1 for none
        Array<int8_t> data;
    };
    struct Region {
        int x = 0, y = 0;
        File ground, locs, underwaterGround, underwaterLocs;
        File npcs;       // only behind the login screen
        Key key{};       // to the locs and the NPCs

        int tileX() const;  // where it begins on the map
        int tileY() const;
    };
    static std::vector<Region> regions;

    // For a map put together from others' parts (SceneGraph::dynamicMapRegion): what each zone of a level
    // is, or -1 for nothing. Bits: 1-2 rotation, 3-13 y and 14-23 x of the zone, 24-25 level.
    static int parts[4][13][13];

    static std::vector<MapLabel> labels;  // of the minimap

    // One of these tells what to load, and moveTo begins.
    static void useRegionsAround(int zoneX, int zoneY, ArrayView<const Key> keys);
    static void useRegionsOfParts(ArrayView<const Key> keys);
    static void loadLoginScreen();  // around the camera; both at once
    static void moveTo(int plane, int zoneX, int zoneY, int x, int y, bool isLoginScreen = false);  // x, y: the player's tile

    static void update();  // while loading: gets what is missing, and makes the map once it's all there
    static void begin();   // forgets how much was missing
    static int getPercent();  // of what was missing that is there now; -1 if nothing was

    static void updateLevel();  // loads or draws what another level needs

    static void readGround(Terrain& terrain);
    static void readLocs(Terrain& terrain);
};

} // namespace rt4

#endif
