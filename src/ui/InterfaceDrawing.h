// Draws the interfaces that are open, all of the screen, and puts what is under the mouse in the menu.
#ifndef RT4_UI_INTERFACEDRAWING_H
#define RT4_UI_INTERFACEDRAWING_H

#include <memory>

namespace rt4 {

class Client;

class InterfaceDrawing {
    Client& client_;

public:
    explicit InterfaceDrawing(Client& client);
    ~InterfaceDrawing();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only InterfaceDrawing.cpp knows

    void draw();
    void drawTooltip();  // what a click would do: where an interface has it, or else in the view of the game

    int designSprite = -1, activeDesignSprite = -1;  // of the button for men or women, until and once it is chosen
};

} // namespace rt4

#endif
