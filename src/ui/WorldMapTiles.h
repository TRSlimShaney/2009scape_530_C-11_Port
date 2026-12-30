#ifndef RT4_WORLDMAPTILES_H
#define RT4_WORLDMAPTILES_H

#include <cstdint>
#include <vector>

#include "ui/PackedTiles.h"

namespace rt4 {

class Client;
class ByteReader;

// What is on each tile of the map that the world map shows. Its tiles count from the top left.
class WorldMapTiles {
    Client& client_;

public:
    // 64 by 64 tiles, row after row. What none of them has is empty.
    struct Chunk {
        PackedTiles ground;        // colors
        PackedTiles lower, upper;  // overlays: the FloType + 1, how it is turned (from bit 8) and its shape (10)
        PackedTiles walls;
        PackedTiles scenery;  // the MsiType + 1, how it is turned (from bit 14), its width (16) and length (20)
        PackedTiles icons;    // + 1
    };
    struct Icon { int id, x, y; };  // and the bottom left tile of its chunk

    const int originX, originY;  // the bottom left tile, in the world
    const int width, length;
    std::vector<Icon> icons;

    // background: the color where the map is empty, or -1 for the sea
    WorldMapTiles(Client& client, int originX, int originY, int width, int length, int background);

    void readGround(ByteReader& data);
    void readOverlays(ByteReader& data, bool isUpper);
    void readLocs(ByteReader& data);

    const Chunk* chunkAt(int x, int y) const;  // or null
    int backgroundAt(int x, int y) const;
    int colorOf(int overlay) const { return overlayColors_[overlay & 0xFF]; }  // 0 for none and -1 for one that is not seen

    static void pickTint(Client& client);  // the ground is a little different every time

private:
    std::vector<Chunk> chunks_;
    std::vector<int> overlayColors_;  // by id
    int background_;

    template <typename Read> void readTiles(ByteReader& data, const Read& read);
};

} // namespace rt4

#endif
