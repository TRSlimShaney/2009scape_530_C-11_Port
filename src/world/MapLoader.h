#ifndef RT4_MAPLOADER_H
#define RT4_MAPLOADER_H

#include <memory>
#include <cstdint>
#include <vector>

#include "config/MapLabel.h"
#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

class Client;
class Terrain;

// Loads the map around the player when the server or the login screen moves there. The map's files are of
// regions of 64x64 tiles; zones are 8x8 tiles.
class MapLoader {
    Client& client_;

public:
    explicit MapLoader(Client& client);
    ~MapLoader();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only MapLoader.cpp knows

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

        int tileX(Client& client) const;  // where it begins on the map
        int tileY(Client& client) const;
    };
    std::vector<Region> regions;

    // Not in the original: until places.end() the types of all objects on the map come from its packs (PlaceFiles).
    void beginTypes();

    // For a map put together from others' parts (SceneGraph::dynamicMapRegion): what each zone of a level
    // is, or -1 for nothing. Bits: 1-2 rotation, 3-13 y and 14-23 x of the zone, 24-25 level.
    int parts[4][13][13]{};

    std::vector<MapLabel> labels;  // of the minimap

    // One of these tells what to load, and moveTo begins.
    void useRegionsAround(int zoneX, int zoneY, ArrayView<const Key> keys);
    void useRegionsOfParts(ArrayView<const Key> keys);
    void loadLoginScreen();  // around the camera; both at once
    void moveTo(int plane, int zoneX, int zoneY, int x, int y, bool isLoginScreen = false);  // x, y: the player's tile

    void update();  // while loading: gets what is missing, and makes the map once it's all there
    void begin();   // forgets how much was missing
    int getPercent();  // of what was missing that is there now; -1 if nothing was

    // Not in the original: near the edge, where the server is about to send the next map, a console begins to read what that
    // has and this one hasn't.
    void readAhead();
    void updateLevel();  // loads or draws what another level needs

    void readGround(Terrain& terrain);
    void readLocs(Terrain& terrain);
};

} // namespace rt4

#endif
