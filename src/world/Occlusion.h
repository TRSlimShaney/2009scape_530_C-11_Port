#ifndef RT4_OCCLUSION_H
#define RT4_OCCLUSION_H

#include <memory>

namespace rt4 {

class Client;

// What can't be seen because a large wall or floor is before it. Places are as in SceneGraph: x and y
// on the map in 128ths of a tile, heights going down.
class Occlusion {
    Client& client_;

public:
    explicit Occlusion(Client& client);
    ~Occlusion();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Occlusion.cpp knows

    struct Box { int minX, maxX, minY, maxY, minHeight, maxHeight; };
    enum Kind { WALL_ACROSS_X, WALL_ACROSS_Y, FLOOR };  // flat along that direction

    void clear();
    void add(Kind kind, const Box& box);  // which has no thickness in one direction
    int count();

    void setCamera(int x, int y, int height);  // picks the ones that hide something from there
    void startDrawing();                       // forgets which tiles were hidden

    bool isHidden(int x, int y, int height);
    bool isGroundHidden(int level, int x, int y);
    bool isHiddenAbove(int level, int x, int y, int height);  // from the ground to a height above it
    bool isWallHidden(int level, int x, int y, int side);     // a Side
    bool isAreaHidden(int level, int xMin, int xMax, int yMin, int yMax, int height);
};

} // namespace rt4

#endif
