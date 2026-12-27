#ifndef RT4_LIGHT_H
#define RT4_LIGHT_H

#include <cstdint>
#include <vector>

#include "core/Object.h"
#include "core/Owned.h"
#include "world/LightMesh.h"

namespace rt4 {

class Client;
class Buffer;

// A lamp on the map
struct Light {
    Light(Client& client, Buffer& buffer);

    int level;
    bool extendsDown, extendsUp;  // to the other levels
    bool onBridge = false;
    int x, y, z;
    int color;  // 0xRRGGBB
    Owned<LightMesh> mesh;  // what it lights on the ground; null if nothing

    // The tiles it reaches: up to a number of tiles from its own on either side, with a range for each row
    struct Row { int first, count; };  // counted from the west side
    int radius;
    std::vector<Row> rows;  // from the south
    // Calls use(x, y) for those in a part of the map, without its last column and row, until it gives true.
    template <typename Use>
    bool anyTile(int fromX, int toX, int fromY, int toY, Use use) const {
        const int west = (x >> 7) - radius, south = (y >> 7) - radius;
        for (int atY = south < fromY ? fromY : south; atY < toY && atY <= south + radius * 2; atY++) {
            const Row& row = rows[atY - south];
            const int first = west + row.first, end = first + row.count;
            for (int atX = first < fromX ? fromX : first; atX < toX && atX < end; atX++) {
                if (use(atX, atY)) return true;
            }
        }
        return false;
    }

    // How its brightness goes up and down
    enum Wave { STEADY, SINE, SAWTOOTH, NOISE, SQUARE, TRIANGLE };
    struct Flicker {
        int wave, speed;
        int range, least;  // of the brightness, in 2048ths
    };
    static const int OWN_FLICKER = 31;  // of LightType, instead of one of the usual ones
    int flickerPreset;
    Flicker flicker;
    int phase;
    bool isSteady = false;  // never flickers
    void animate(int cycle, bool isStill);

    float brightness = 0.0f;
    float diffuse[4];  // the color of that, for OpenGL
};

} // namespace rt4

#endif
