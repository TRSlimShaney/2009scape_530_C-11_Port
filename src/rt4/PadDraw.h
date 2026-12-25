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
    static constexpr jint HEIGHT = 17;  // of a button and its text

    static void fill(jint x, jint y, jint width, jint height, jint colour, jint alpha);
    static void frame(jint x, jint y, jint width, jint height, jint colour);
    static void line(jint x1, jint y1, jint x2, jint y2, jint colour);
    static void text(const jvm::Ref<JagString>& s, jint x, jint y, jint colour, bool shadow = true);  // y: the top
    static jvm::Ref<JagString> string(const std::string& s);  // JagString::parse takes some characters as codes
    // Outside the viewport: SD draws only what changed, so there again next time, without this if it is gone.
    static void changed(jint x, jint y, jint width, jint height);
    static jint textWidth(const jvm::Ref<JagString>& s);
    // A button by its name on an Xbox controller. Returns its width.
    static jint button(platform::Gamepad::Button button, jint x, jint y);
    static jint buttonWidth(platform::Gamepad::Button button);
};

} // namespace rt4

#endif
