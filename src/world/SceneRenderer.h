#ifndef RT4_SCENERENDERER_H
#define RT4_SCENERENDERER_H

namespace rt4 {

// Draws what SceneGraph has, from the back to the front: in SD that is what hides things behind others,
// in HD it is for what can be seen through. A click on the ground is looked up on the way.
class SceneRenderer {
public:
    struct Camera {
        int x, y, height;  // on the map in 128ths of a tile, heights going down
        int pitch, yaw;
    };

    // playerX, playerY: the tile the player is on. Things near it go on moving while they are out of view.
    static void draw(const Camera& camera, int playerX, int playerY);

    // The tiles close enough to be seen, without the last ones
    static int fromX, toX, fromY, toY;
    static bool isAnyInView(int minX, int maxX, int minY, int maxY);  // of these tiles, with the last ones
};

} // namespace rt4

#endif
