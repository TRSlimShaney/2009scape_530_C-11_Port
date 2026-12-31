// One frame of the game's scene in SD, as whole models and the triangles between them: written by the PC client
// (src/graphics/SceneSaver) and drawn by the test program for a PlayStation 2 beside this file. All numbers have their
// lowest byte first, as both have it, and each part begins at a multiple of 16 bytes. It has things from the game's files,
// so it doesn't belong in the repository.
#ifndef RT4_PS2_SCENEFILE_H
#define RT4_PS2_SCENEFILE_H

#include <cstdint>

namespace scene {

struct Part {
    uint32_t at, count;  // bytes from the start of the file, and how many there are
};

struct Header {
    static const uint32_t MAGIC = 0x53345452, VERSION = 2;  // "RT4S"

    uint32_t magic, version;
    int32_t width, height;      // of the picture
    int32_t centerX, centerY;   // what the camera looks at
    Part palette;               // uint32_t: 0xRRGGBB of the game's 65536 colors
    Part textures;              // Texture
    Part shapes;                // Shape
    Part placements;            // Placement
    Part corners;               // Corner
    Part steps;                 // Step
    Part poses;                 // Pose
    uint32_t bytes;             // of the whole file
    uint32_t unused[3];
};

struct Texture {
    uint32_t size;      // pixels across, and down
    uint32_t opaque;    // or color 0 is see-through
    uint32_t colorsAt;  // 256 of uint32_t: 0xRRGGBB
    uint32_t placesAt;  // uint8_t of each pixel, among those
};

// A model. Placements of the same one share it.
struct Shape {
    Part vertices;  // int16_t[3]
    Part faces;     // Face, in the order of the groups
    Part groups;    // Group
    uint32_t uvsAt; // FaceUv
    int16_t lowest[3], highest[3];  // the box around it
};

struct Group {  // that can be drawn in one go
    int32_t texture;  // or -1
    uint32_t firstFace, faces;
    uint32_t firstUv;
    uint32_t isSeeThrough;
};

struct Face {
    uint16_t corners[3];
    uint16_t colors[3];  // places in the palette; with a texture, how light it is: 128 leaves it as it is
    uint16_t alpha;      // 0 is opaque
    uint16_t unused;
};

struct FaceUv {
    static const int ONE = 4096;
    int16_t uv[3][2];  // of each corner: from 0 to ONE over the texture, which repeats
};

struct Placement {
    float toCamera[3][4];  // from a vertex and 1 to x, y and z before the camera. On the picture that is center + x * 512 / z.
    float bias;            // how much nearer it counts: added to 1 / z
    uint32_t shape;
    uint32_t moves;        // its vertices were made for this frame
    uint32_t unused;
};

struct Corner {  // of a triangle that is on the picture already
    float x, y;
    float near;       // 1 / z and the bias
    uint8_t rgba[4];  // alpha: 128 covers what is there
    float s, t, q;    // s / q and t / q are the place in the texture, from 0 to 1
    float unused;
};

struct Step {  // in the order they are drawn
    enum Kind { PLACEMENTS, SEE_THROUGH_PLACEMENTS, TRIANGLES };
    uint32_t kind;
    uint32_t first, count;  // placements (of the second kind, only their see-through groups), or triangles of three corners
    int32_t texture;        // of triangles, or -1
    uint32_t isGround;      // of triangles: they leave no depth
    uint32_t isSeeThrough;  // of triangles
};

// How a model was animated for the scene: once for each animation, so that some have several. For measuring how long that
// takes; the shapes are as they were afterwards.
struct Pose {
    uint32_t vertices;
    uint32_t beforeAt, afterAt;  // int16_t[3] of each
    uint32_t bonesAt;            // uint16_t: the block of a BoneGroups
    uint32_t sourcesAt;          // int16_t of each vertex, or 0
    Part changes;                // Change
    uint32_t unused;
};

struct Change {  // as posing::transform takes it
    int32_t type, x, y, z;
    int32_t mask;
    uint32_t bonesAt, bones;  // uint8_t
    uint32_t matrixAt;        // int32_t[15], or 0
};

} // namespace scene

#endif
