// A picture over the finished frame, and the input that goes to it instead of the game while it is
// open: what the port's own menu (rt4/PortMenu.cpp) is made of. Not in the original.
//
// F10 opens and closes it (the game uses F1 to F8 and Esc). The platform layer shows it over both the
// software renderer's window and the HD renderer's, at the window's own pixels.
#ifndef RT4_PLATFORM_OVERLAY_H
#define RT4_PLATFORM_OVERLAY_H

#include <cstdint>
#include <vector>

union SDL_Event;

namespace platform {

class Overlay {
public:
    enum Key { UP, DOWN, LEFT, RIGHT, ENTER, BACK, ERASE };
    struct Input {
        enum Kind { KEY, TEXT, MOVE, CLICK, RIGHT_CLICK, WHEEL } kind;
        int x, y;  // MOVE and the clicks: in the window. KEY: x is a Key.
                   // TEXT: x is a character typed or pasted, of ASCII's printable ones. WHEEL: y, up positive
    };
    // 0xAARRGGBB, the alpha not multiplied in, with its top left corner's place in the window.
    struct Picture {
        int x, y, width, height;
        std::vector<uint32_t> pixels;
        Picture() : x(0), y(0), width(0), height(0) {}
    };

    static bool isOpen();
    static void close();
    static void toggle();
    // A key from elsewhere than the keyboard, while it is open.
    static void press(Key key);
    // The next input since it opened, for the game's thread. False when there is none.
    static bool next(Input& input);
    // What to show while it is open. The rest of the window is darkened.
    static void show(const Picture& picture);

    // For Platform.cpp. capture: true when the event is the overlay's, not the game's.
    static bool capture(const SDL_Event& e);
    // The picture to show now; false for none.
    static bool current(Picture& picture);
    // Draws it into the current GL context's back buffer, leaving the GL state as it was.
    static void drawGl(int windowWidth, int windowHeight);
    static constexpr uint32_t DIM = 0x80000000;  // over the window, under the picture
};

// Platform.cpp: has the windows of the software renderer shown again.
void overlayChanged();

} // namespace platform

#endif
