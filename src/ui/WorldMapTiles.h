#ifndef RT4_WORLDMAPTILES_H
#define RT4_WORLDMAPTILES_H

#include <cstdint>
#include <vector>

namespace rt4 {

class Client;
class Buffer;

// What is on each tile of the map that the world map shows. Its tiles count from the top left.
class WorldMapTiles {
    Client& client_;

public:
    struct Overlays {
        std::vector<uint8_t> ids;     // of FloTypes, + 1
        std::vector<uint8_t> shapes;  // and in the lowest two bits, how it is turned
    };
    // 64 by 64 tiles, row after row. What none of them has is empty.
    struct Chunk {
        std::vector<int> ground;  // colors
        Overlays lower, upper;
        std::vector<uint8_t> walls;
        std::vector<int> scenery;  // the MsiType + 1, how it is turned (from bit 14), its width (16) and length (20)
        std::vector<int> icons;    // + 1
    };
    struct Icon { int id, x, y; };  // and the bottom left tile of its chunk

    const int originX, originY;  // the bottom left tile, in the world
    const int width, length;
    std::vector<Icon> icons;

    // background: the color where the map is empty, or -1 for the sea
    WorldMapTiles(Client& client, int originX, int originY, int width, int length, int background);

    void readGround(Buffer& data);
    void readOverlays(Buffer& data, bool isUpper);
    void readLocs(Buffer& data);

    const Chunk* chunkAt(int x, int y) const;  // or null
    int backgroundAt(int x, int y) const;
    int colorOf(const Overlays& overlays, int tile) const;  // of a chunk; 0 for none and -1 for one that is not seen

    static void pickTint(Client& client);  // the ground is a little different every time

private:
    std::vector<Chunk> chunks_;
    std::vector<int> overlayColors_;  // by id
    int background_;

    template <typename Read> void readTiles(Buffer& data, const Read& read);
};

} // namespace rt4

#endif
