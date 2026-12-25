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
class JagString;

class PadFocus {
public:
    struct Rect { int left, top, right, bottom; };

    static bool active();
    static void frame(double seconds, int way);  // way: an Overlay::Key that was pressed, or -1
    static void button(platform::Gamepad::Button button);
    static void inventory();  // opens it if need be, and goes there
    static void leave();
    static void openTab(const jvm::Ref<JagString>& name, bool panel = true);  // or, not in their panel, another button there
    static bool map();  // the world map is open: the left stick moves that
    // The D-pad's shortcuts, by an Overlay::Key: to what has the focus, and using it.
    static void assign(int way);
    static void shortcut(int way);
    static int takeWheel();  // what the right stick scrolled since the last call

    // For Cs1ScriptRunner, as it draws.
    static void begin();
    static void end();
    static void window(bool entered);  // a dialogue, a bank and so on, and all in it
    static void cover(int left, int top, int right, int bottom);  // what is under it can't be clicked
    static void found(const jvm::Ref<Component>& component, int x, int y, int left, int top, int right, int bottom);
    static void draw();  // over all of them

    // Which of some is next from one that way, or -1.
    static int nearest(const std::vector<Rect>& all, const Rect& from, int way);
};

} // namespace rt4

#endif
