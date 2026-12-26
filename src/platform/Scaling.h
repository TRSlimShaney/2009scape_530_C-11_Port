// The software renderer's fixed 765 x 503 picture enlarged to its window. Not in the original, which shows it
// at its own size. The game knows nothing of it: Platform.cpp enlarges what it presents, and gives the
// mouse's place as if it hadn't.
#ifndef RT4_PLATFORM_SCALING_H
#define RT4_PLATFORM_SCALING_H

namespace platform {

struct Scaling {
    struct Box { int x, y, width, height; };

    static void enable(bool on);
    static bool enabled();
    // The HD canvas is smaller than its window and drawn over all of it (GameShell::fitCanvas).
    static void fillWindow(bool on);
    static bool fillsWindow();

    // Where canvas, which has a place of its own in the window, is shown: as large as fits with its
    // shape, in the middle.
    static Box fit(int windowWidth, int windowHeight, const Box& canvas);
    // How many times each pixel is repeated each way before the picture is brought to its size with
    // bilinear filtering (sharp-bilinear): so edges are soft for less than a pixel of the window, and
    // not at all where the size is a multiple.
    static int repeat(const Box& canvas, const Box& shown);
    // A place in the window as it would be without scaling.
    static void toCanvas(const Box& canvas, const Box& shown, int& x, int& y);
};

} // namespace platform

#endif
