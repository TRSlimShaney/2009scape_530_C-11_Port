#ifndef RT4_MINIMAP_H
#define RT4_MINIMAP_H

#include <array>

#include "ui/HintArrow.h"

namespace rt4 {

class Component;

class MiniMap {
public:
    static int state;          // what the server lets of it be seen and used: see hidesMap and so on
    static int flagX, flagY;   // the tile the player walks to; none if flagX is 0
    static int clickX, clickY;  // where on it the user clicked
    static std::array<HintArrow, 4> arrows;

    // It isn't quite turned or as large as it should be, against programs that click on it.
    static int extraAngle, extraZoom;

    static void reset();  // for a new player
    static void drift();  // turns and zooms it a little, now and then

    static void draw(const Component& component, int x, int y);
    static void drawCompass(const Component& component, int x, int y);
    static void addMenuEntries(const Component& component, int mouseX, int mouseY);  // to walk to that point of it
};

} // namespace rt4

#endif
