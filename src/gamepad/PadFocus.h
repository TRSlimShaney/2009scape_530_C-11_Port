// Not in the original: moving through interfaces with a controller. What can be used is noted as the interfaces are
// drawn, and one of those has the focus. The pointer is held there, unseen, so that highlights, tooltips,
// options and clicks are the game's own.
#ifndef RT4_PADFOCUS_H
#define RT4_PADFOCUS_H

#include <memory>
#include <vector>
#include "core/Object.h"
#include "core/Text.h"
#include "platform/Gamepad.h"

namespace rt4 {

class Client;
class Component;

class PadFocus {
    Client& client_;

public:
    explicit PadFocus(Client& client);
    ~PadFocus();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only PadFocus.cpp knows

    struct Rect { int left, top, right, bottom; };

    bool active();
    void frame(double seconds, int way);  // way: an Overlay::Key that was pressed, or -1
    void button(platform::Gamepad::Button button);
    void inventory();  // opens it if need be, and goes there
    void leave();
    void drawMapHint();
    void openTab(const Text& name, bool panel = true);  // or, not in their panel, another button there
    void moveTo(int id);  // to a component, if it is there
    bool map();  // the world map is open: the left stick moves that
    // The D-pad's shortcuts, by an Overlay::Key: to what has the focus, and using it.
    void assign(int way);
    void shortcut(int way);
    int takeWheel();  // what the right stick scrolled since the last call

    // For InterfaceDrawing, as it draws.
    void begin();
    void end();
    void enterWindow(const Rect& rect);  // a dialogue, a bank and so on, and all in it
    void leaveWindow();
    void cover(int left, int top, int right, int bottom);  // what is under it can't be clicked
    void found(const Ref<Component>& component, int x, int y, int left, int top, int right, int bottom);
    void draw();  // over all of them

    // Which of some is next from one that way, or -1.
    static int nearest(const std::vector<Rect>& all, const Rect& from, int way);

    // The top of a label of some height for what is at a place: above that or below, but for something in a window (null: it
    // isn't in one) outside of the window, if there is room, so that it covers nothing in there.
    static int labelTop(const Rect& at, const Rect* window, int height, int canvasHeight);
};

} // namespace rt4

#endif
