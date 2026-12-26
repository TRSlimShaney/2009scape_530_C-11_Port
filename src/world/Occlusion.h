#ifndef RT4_OCCLUSION_H
#define RT4_OCCLUSION_H

namespace rt4 {

// What can't be seen because a large wall or floor is before it. Places are as in SceneGraph: x and y
// on the map in 128ths of a tile, heights going down.
class Occlusion {
public:
    struct Box { int minX, maxX, minY, maxY, minHeight, maxHeight; };
    enum Kind { WALL_ACROSS_X, WALL_ACROSS_Y, FLOOR };  // flat along that direction

    static void clear();
    static void add(Kind kind, const Box& box);  // which has no thickness in one direction
    static int count();

    static void setCamera(int x, int y, int height);  // picks the ones that hide something from there
    static void startDrawing();                       // forgets which tiles were hidden

    static bool isHidden(int x, int y, int height);
    static bool isGroundHidden(int level, int x, int y);
    static bool isHiddenAbove(int level, int x, int y, int height);  // from the ground to a height above it
    static bool isWallHidden(int level, int x, int y, int side);     // a Side
    static bool isAreaHidden(int level, int xMin, int xMax, int yMin, int yMax, int height);
};

} // namespace rt4

#endif
