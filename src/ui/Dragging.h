// A component of an interface that is moved with the mouse, inside of another.
#ifndef RT4_UI_DRAGGING_H
#define RT4_UI_DRAGGING_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class Component;

class Dragging {
    Client& client_;

public:
    explicit Dragging(Client& client);
    ~Dragging();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Dragging.cpp knows

    Ref<Component> component;  // or null
    Ref<Component> area;       // that it can't leave
    Ref<Component> target;     // what it is over, of those it can be dropped on
    bool hasMoved = false;             // far enough, and for long enough: it is no click
    int cycles = 0;                // since it was taken

    struct Point { int x, y; };
    Point position();  // where it is to be drawn: at the mouse

    void start(const Ref<Component>& component, int grabX, int grabY);  // by that point of it
    void cancel();
    void update();  // every cycle

    // Every cycle the components are looked for again, as they may have gone.
    void startSearch();
    void foundComponent(int x, int y);
    void foundArea(int x, int y);
    bool isAreaFound();
};

} // namespace rt4

#endif
