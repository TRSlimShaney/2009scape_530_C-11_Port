#ifndef RT4_MINIMAP_H
#define RT4_MINIMAP_H

#include <array>

#include "graphics/KeptArea.h"

#include "ui/HintArrow.h"

namespace rt4 {

class Client;
class Component;

class MiniMap {
    Client& client_;


public:
    explicit MiniMap(Client& client) : client_(client) {}

    int state = 0;          // what the server lets of it be seen and used: see hidesMap and so on
    int flagX = 0, flagY = 0;   // the tile the player walks to; none if flagX is 0
    int clickX = 0, clickY = 0;  // where on it the user clicked
    std::array<HintArrow, 4> arrows;

    // It isn't quite turned or as large as it should be, against programs that click on it.
    int extraAngle = 0, extraZoom = 0;

    void reset();  // for a new player
    void drift();  // turns and zooms it a little, now and then

    void draw(const Component& component, int x, int y);
    void drawCompass(const Component& component, int x, int y);
    void addMenuEntries(const Component& component, int mouseX, int mouseY);  // to walk to that point of it

private:
    // Not in the original: as long as the software renderer's picture stays as it was, it isn't turned again.
    typedef std::array<int, 12> Look;  // all that it depends on
    Look shown_{};
    bool isKept_ = false;
    KeptArea kept_;

    void drawPicture(const Component& component, int x, int y);
    bool turnPicture(const Component& component, int x, int y, int middleX, int middleY);  // false if not all of it was drawn

    int driftCycles_ = 0, turn_ = 2, grow_ = 1;  // for drift()
};

} // namespace rt4

#endif
