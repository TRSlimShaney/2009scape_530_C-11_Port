// The parts of the screen that are drawn as one, only when something in them has changed: the outermost
// components of the interfaces. In HD everything is drawn in every frame.
#ifndef RT4_UI_SCREENAREAS_H
#define RT4_UI_SCREENAREAS_H

namespace rt4 {

class Client;

class ScreenAreas {
    Client& client_;


public:
    explicit ScreenAreas(Client& client) : client_(client) {}

    struct Area {
        int x, y, width, height;
        bool isStale;    // it is to be drawn in the next frame
        bool isDrawn;    // in this frame
        bool isChanged;  // since it was last copied to the window
    };
    static const int MOST = 100;
    Area all[MOST] = {};
    int count = 0;

    int cycle = -2;  // of the frame that they are for, or -2
    void beginFrame();  // draws the stale ones
    void clear() { count = 0; }
    int add(int x, int y, int width, int height);  // and says which it is

    void redraw(int x, int y, int width, int height);  // those that this touches
    void redrawAll();
    void change(int x, int y, int width, int height);  // something was drawn over them
    void changeAll();
    void showAll();  // they were copied to the window
};

} // namespace rt4

#endif
