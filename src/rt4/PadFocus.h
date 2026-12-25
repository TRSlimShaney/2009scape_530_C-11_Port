// Not in Java: moving through interfaces with a controller. What can be used is noted as the interfaces are
// drawn, and one of those has the focus. The pointer is held there, unseen, so that highlights, tooltips,
// options and clicks are the game's own.
#ifndef RT4_PADFOCUS_H
#define RT4_PADFOCUS_H

#include <vector>
#include "jvm/jvm.h"
#include "platform/Gamepad.h"

namespace rt4 {

class Component;

class PadFocus {
public:
    struct Rect { jint left, top, right, bottom; };

    static bool active();
    static void frame(double seconds, int way);  // way: an Overlay::Key that was pressed, or -1
    static void button(platform::Gamepad::Button button);
    static void inventory();  // opens it if need be, and goes there
    static void leave();
    static jint takeWheel();  // what the right stick scrolled since the last call

    // For Cs1ScriptRunner, as it draws.
    static void begin();
    static void end();
    static void window(bool entered);  // a dialogue, a bank and so on, and all in it
    static void cover(jint left, jint top, jint right, jint bottom);  // what is under it can't be clicked
    static void found(const jvm::Ref<Component>& component, jint x, jint y, jint left, jint top, jint right, jint bottom);
    static void draw();  // over all of them

    // Which of some is next from one that way, or -1.
    static int nearest(const std::vector<Rect>& all, const Rect& from, int way);
};

} // namespace rt4

#endif
