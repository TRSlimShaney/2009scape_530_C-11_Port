// Not in Java: what PadControls draws over the game, with the game's own fonts and in either renderer.
// Coordinates are the canvas's.
#ifndef RT4_PADDRAW_H
#define RT4_PADDRAW_H

#include <string>
#include <string>
#include "jvm/jvm.h"
#include "platform/Gamepad.h"

namespace rt4 {

class JagString;

class PadDraw {
public:
    static constexpr int HEIGHT = 17;  // of a button and its text

    static void fill(int x, int y, int width, int height, int colour, int alpha);
    static void frame(int x, int y, int width, int height, int colour);
    static void line(int x1, int y1, int x2, int y2, int colour);
    static void text(const jvm::Ref<JagString>& s, int x, int y, int colour, bool shadow = true);  // y: the top
    static jvm::Ref<JagString> string(const std::string& s);  // JagString::parse takes some characters as codes
    // Outside the viewport: SD draws only what changed, so there again next time, without this if it is gone.
    static void changed(int x, int y, int width, int height);
    static int textWidth(const jvm::Ref<JagString>& s);
    // A button by its name on an Xbox controller. Returns its width.
    static int button(platform::Gamepad::Button button, int x, int y);
    static int buttonWidth(platform::Gamepad::Button button);
};

} // namespace rt4

#endif
