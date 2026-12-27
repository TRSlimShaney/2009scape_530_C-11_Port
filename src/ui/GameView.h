// The part of the screen with the scene in it: how it is fitted in, and what is drawn on it.
#ifndef RT4_UI_GAMEVIEW_H
#define RT4_UI_GAMEVIEW_H

#include <cstdint>

namespace rt4 {

class Client;

class GameView {
    Client& client_;


public:
    explicit GameView(Client& client) : client_(client) {}

    // What scripts say about it, all for HD. The zoom goes from near to far as the view gets taller;
    // the width it shows has limits, beyond which there are black bars.
    struct Limits {
        int16_t nearZoom, farZoom;
        int16_t minZoom, maxZoom;
        int16_t minFov, maxFov;
        int16_t minDistance, maxDistance;  // of the camera
    };
    Limits limits = {256, 205, 1, 32767, 1, 32767, 256, 320};

    int x = 0, y = 0, width = 0, height = 0;
    int zoom = 0;       // 256 in SD
    int frame = 0;      // counts those drawn
    bool isLoading = true;  // the map's not all there yet: there is a text instead of it
    bool isDepthUsed = false;  // (HD) what is drawn next has to clear the depth buffer to be in front

    // Finds the place of the scene in a component: x to zoom.
    void fit(int left, int top, int boxWidth, int boxHeight, bool paintsBars);
    void draw(int left, int top, int boxWidth, int boxHeight, bool isWithoutPeople);

    // Where a point above the ground is seen, from the corner of the view. Behind the camera: -1, -1
    struct Spot {
        int x, y;
        bool isInFront;
        bool isVisible() const { return x > -1; }
    };
    Spot project(int xFine, int yFine, int above);
};

} // namespace rt4

#endif
