// A component of an interface that is moved with the mouse, inside of another.
#ifndef RT4_UI_DRAGGING_H
#define RT4_UI_DRAGGING_H

#include "core/Object.h"

namespace rt4 {

class Component;

class Dragging {
public:
    static Ref<Component> component;  // or null
    static Ref<Component> area;       // that it can't leave
    static Ref<Component> target;     // what it is over, of those it can be dropped on
    static bool hasMoved;             // far enough, and for long enough: it is no click
    static int cycles;                // since it was taken

    struct Point { int x, y; };
    static Point position();  // where it is to be drawn: at the mouse

    static void start(const Ref<Component>& component, int grabX, int grabY);  // by that point of it
    static void cancel();
    static void update();  // every cycle

    // Every cycle the components are looked for again, as they may have gone.
    static void startSearch();
    static void foundComponent(int x, int y);
    static void foundArea(int x, int y);
    static bool isAreaFound();
};

} // namespace rt4

#endif
