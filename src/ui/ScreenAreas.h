// The parts of the screen that are drawn as one, only when something in them has changed: the outermost
// components of the interfaces. In HD everything is drawn in every frame.
#ifndef RT4_UI_SCREENAREAS_H
#define RT4_UI_SCREENAREAS_H

namespace rt4 {

class ScreenAreas {
public:
    struct Area {
        int x, y, width, height;
        bool isStale;    // it is to be drawn in the next frame
        bool isDrawn;    // in this frame
        bool isChanged;  // since it was last copied to the window
    };
    static const int MOST = 100;
    static Area all[MOST];
    static int count;

    static int cycle;  // of the frame that they are for, or -2
    static void beginFrame();  // draws the stale ones
    static void clear() { count = 0; }
    static int add(int x, int y, int width, int height);  // and says which it is

    static void redraw(int x, int y, int width, int height);  // those that this touches
    static void redrawAll();
    static void change(int x, int y, int width, int height);  // something was drawn over them
    static void changeAll();
    static void showAll();  // they were copied to the window
};

} // namespace rt4

#endif
