// The part of the screen with the scene in it: how it is fitted in, and what is drawn on it.
#ifndef RT4_UI_GAMEVIEW_H
#define RT4_UI_GAMEVIEW_H

#include <cstdint>

namespace rt4 {

class GameView {
public:
    // What scripts say about it, all for HD. The zoom goes from near to far as the view gets taller;
    // the width it shows has limits, beyond which there are black bars.
    struct Limits {
        int16_t nearZoom, farZoom;
        int16_t minZoom, maxZoom;
        int16_t minFov, maxFov;
        int16_t minDistance, maxDistance;  // of the camera
    };
    static Limits limits;

    static int x, y, width, height;
    static int zoom;       // 256 in SD
    static int frame;      // counts those drawn
    static bool isLoading;  // the map's not all there yet: there is a text instead of it
    static bool isDepthUsed;  // (HD) what is drawn next has to clear the depth buffer to be in front

    // Finds the place of the scene in a component: x to zoom.
    static void fit(int left, int top, int boxWidth, int boxHeight, bool paintsBars);
    static void draw(int left, int top, int boxWidth, int boxHeight, bool isWithoutPeople);

    // Where a point above the ground is seen, from the corner of the view. Behind the camera: -1, -1
    struct Spot {
        int x, y;
        bool isInFront;
        bool isVisible() const { return x > -1; }
    };
    static Spot project(int xFine, int yFine, int above);
};

} // namespace rt4

#endif
