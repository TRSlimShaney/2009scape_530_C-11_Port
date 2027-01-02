#ifndef RT4_SCENERENDERER_H
#define RT4_SCENERENDERER_H

#include <memory>
#include <cstdint>

namespace rt4 {

class Client;
class Tile;

// Draws what SceneGraph has, from the back to the front: in SD that is what hides things behind others,
// in HD it is for what can be seen through. A click on the ground is looked up on the way.
class SceneRenderer {
    Client& client_;

public:
    explicit SceneRenderer(Client& client);
    ~SceneRenderer();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only SceneRenderer.cpp knows

    struct Camera {
        int x, y, height;  // on the map in 128ths of a tile, heights going down
        int pitch, yaw;
    };

    // playerX, playerY: the tile the player is on. Things near it go on moving while they are out of view.
    void draw(const Camera& camera, int playerX, int playerY);

    // The tiles close enough to be seen, without the last ones
    int fromX = 0, toX = 0, fromY = 0, toY = 0;
    bool isAnyInView(int minX, int maxX, int minY, int maxY);  // of these tiles, with the last ones

    // How far a tile is in this drawing. Kept apart from the tiles, which are all over the memory: every frame
    // asks this of all of them, and most often that is all. By the place in an array with all tiles of the map.
    static int indexOf(int level, int x, int y) { return (level * SIZE + x) * SIZE + y; }
    bool isUntouched(int index) { return (states_[index] & UNTOUCHED) != 0; }  // it can be seen, and nothing of it is drawn yet
    bool isPending(int index) { return (states_[index] & PENDING) != 0; }      // something of it has yet to be drawn

private:
    enum { UNTOUCHED = 1, PENDING = 2 };
    static const int SIZE = 104, LEVELS = 4;
    uint8_t states_[LEVELS * SIZE * SIZE]{};

    void prepareTiles(int playerX, int playerY);
    void drawTile(Tile* first, bool isForced);
    bool drawTiles(bool isForced);
    void drawByDepth();
    void drawAll(int playerX, int playerY);
};

} // namespace rt4

#endif
