#ifndef RT4_GROUNDMESH_H
#define RT4_GROUNDMESH_H

#include "world/Terrain.h"

namespace rt4 {

class Client;

struct GroundColors {
    int underlay[GroundLevel::SIZE][GroundLevel::SIZE];  // HSL
    int light[GroundLevel::SIZE][GroundLevel::SIZE];     // of the tiles' south-west corners
};

// Makes what OpenGL draws of a level's ground, and of the light that the map's lamps throw on it. It also
// chooses which way tiles without an overlay are split in two, and sets their rotation to that.
void buildGroundMeshes(Client& client, GroundLevel& ground, const GroundColors& colors, int level, bool underwater);

} // namespace rt4

#endif
