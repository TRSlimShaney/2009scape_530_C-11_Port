// Draws the interfaces that are open, all of the screen, and puts what is under the mouse in the menu.
#ifndef RT4_UI_INTERFACEDRAWING_H
#define RT4_UI_INTERFACEDRAWING_H

namespace rt4 {

class InterfaceDrawing {
public:
    static void draw();
    static void drawTooltip();  // what a click would do: where an interface has it, or else in the view of the game
};

} // namespace rt4

#endif
