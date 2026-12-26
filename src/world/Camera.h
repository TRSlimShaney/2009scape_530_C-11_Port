#ifndef RT4_CAMERA_H
#define RT4_CAMERA_H

#include <vector>

#include "core/Array.h"
#include "core/UniqueArray.h"

namespace rt4 {

// Where the world is seen from. Angles are in 2048ths of a turn. Heights go down, as those of the ground.
class Camera {
public:
    static int originX, originY;  // of the map, in tiles of the world

    enum Mode { NONE, FOLLOW, LOCKED, PATH };
    static Mode mode;

    // Now. In 128ths of a tile
    struct View {
        int x = 0, y = 0, height = 0;
        int pitch = 0, yaw = 0;
    };
    static View view;
    static void getDegrees(float& pitch, float& yaw);  // of the view, but more exact
    // What OpenGL's view is more than the whole numbers of view; all 0 without SmoothMotion, and in SD
    struct Exact {
        double x, y, height, pitch, yaw;
    };
    static Exact more;

    // FOLLOW: a little behind the player, at the angles the user wishes
    static int followedX, followedY;
    static double pitch, yaw;
    static void setAngles(int newPitch, int newYaw);
    static void limitAngles();  // after a change of them; keeps the camera above hills, too

    // LOCKED: goes to one place and looks at another, both on a tile of the map and above its ground. The
    // speeds are in 1000ths of the way that is left for each cycle, with a least step; from 100 on it is
    // there at once.
    struct Goal {
        int x, y, height;
        int step, speed;
    };
    static Goal place, target;
    static void goTo(const Goal& newPlace, bool jumps);  // jumps: if it is fast enough
    static void lookAt(const Goal& newTarget);

    // PATH: along one curve while it looks at a point on another. A path has two for each of its points: the
    // point itself and one that the curve leaves it towards.
    struct PathPoint {
        int x, height, y;
    };
    static std::vector<PathPoint> paths[2];
    static bool pathJustEnded;  // a part of it
    static bool followPath(int path, int from, int targetPath, int targetFrom, int startSpeed, int endSpeed);  // false if there is no such path

    enum Shaken { X, HEIGHT, Y, YAW, PITCH };
    struct Shake {
        bool isOn;
        int random, amplitude, frequency;
        int time;
    };
    static UniqueArray<Shake> shakes;  // by what is shaken
    static void shake();         // the view

    static void reset();    // for a new player; MiniMap, too
    static void release();  // back to FOLLOW, without anything special
    static void shift(int x, int y);  // when the map begins somewhere else
    static void update();         // for one cycle
    static void updateForLogin();  // the same behind the login screen
    static void placeBehindPlayer(int viewportHeight);  // the view, if it is for FOLLOW

    // For SmoothMotion
    static void beforeStep();
    static void placeSmoothly(int viewportHeight);  // the view, on its way from where it was before the step
};

} // namespace rt4

#endif
