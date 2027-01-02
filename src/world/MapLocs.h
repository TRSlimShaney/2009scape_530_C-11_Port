#ifndef RT4_MAPLOCS_H
#define RT4_MAPLOCS_H

#include <cstdint>
#include <functional>

#include "core/Array.h"
#include "core/Grid.h"
#include "core/Object.h"

namespace rt4 {

class Client;
class Entity;
class LocType;
struct MapPart;
class Terrain;

// The tiles an object takes up, and the ground there
struct LocSite {
    int width, length;  // as it is turned
    int fineX, fineY;   // its middle, in 128ths of a tile
    int height;         // of the ground at the middle, going down
    int aboveGround;    // how far that is below the ground of level 0; less than 0 is higher up
    const Grid<int>* heights;       // of its level's ground, for as long as the map stays
    const Grid<int>* heightsAbove;  // of the next level's, or null

    // rotation: in quarters
    LocSite(Client& client, const LocType& type, int level, int x, int y, int rotation);
};

// Puts objects ("locs": walls, trees, doors) on the map, changes them and takes them away
class MapLocs {
public:
    // A tile has one of each.
    enum Layer { WALL, WALL_DECOR, SCENERY, GROUND_DECOR };
    static int layerOf(int shape);

    // From a file with a region of 64x64 tiles
    static void load(Client& client, Terrain& terrain, const Array<int8_t>& data, int regionX, int regionY);
    static void loadChunk(Client& client, Terrain& terrain, const Array<int8_t>& data, const MapPart& chunk);

    // As it was when the map was loaded, from its key in the scene, but without the light of what it touches. groundLevel:
    // whose ground it is on. isSecond: of two models. Null without one.
    // For the pack of a place (PlaceFiles): what makeModel needs, even if it is still here
    static void keepSources(Client& client, int64_t key, bool isSecond);
    static void prepareModel(Client& client, int64_t key, bool isSecond);  // the part of makeModel that is the same elsewhere
    static bool sharesLight(Client& client, int64_t key);  // with what it touches: whether makeModel gives one that can merge
    static Ref<Entity> makeModel(Client& client, int64_t key, int groundLevel, bool isSecond);
    // Not in the original: makes the packs of a region without the game, for rt4-media. locsOf: the file of a region, or null,
    // also for those around it. They have at least what NearModels and, in SD, load ask for.
    typedef std::function<Array<int8_t>(int regionX, int regionY)> LocsOf;
    static void makePacks(Client& client, int regionX, int regionY, const LocsOf& locsOf, bool isUnderwater);

    // What is there goes away; an id of -1 leaves it empty.
    static void replace(Client& client, int level, int layer, int x, int y, int id, int shape, int rotation);
    static void animate(Client& client, int level, int layer, int x, int y, int shape, int rotation, int seqId);  // -1 stops it
};

} // namespace rt4

#endif
