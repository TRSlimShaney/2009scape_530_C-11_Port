// The menu of what can be done with what is under the mouse. It is made anew for each frame, until it is
// opened with the right button. A click does the last option, which is shown on top.
#ifndef RT4_UI_MINIMENU_H
#define RT4_UI_MINIMENU_H

#include <memory>
#include <cstdint>
#include <vector>

#include "core/Object.h"
#include "core/Random.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Component;

class MiniMenu {
    Client& client_;

public:
    explicit MiniMenu(Client& client);
    ~MiniMenu();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only MiniMenu.cpp knows

    struct Entry {
        Text op, name;     // what to do, and with what
        int action;        // one of MenuActions
        int64_t key;       // of a person or thing in the world, or the number of an item or option
        int a, b;          // its tile; or its slot or number in a component, and that
        int cursor;        // while it is what a click does, or -1

        Entry(const Text& op, const Text& name, int action, int64_t key, int a, int b, int cursor = -1);
        Text text() const;
        bool isOnMap() const { return key != 0; }  // for the ground: it was chosen on the minimap, not in the view
    };
    std::vector<Entry> entries;
    int size() { return (int)entries.size(); }
    const Entry& top();  // what a click would do

    void add(const Entry& entry);  // unless the menu is open
    void clear();                  // but for Cancel
    void truncate(int size);
    void sort();
    void removeInterfaces();       // those for components, as an interface was opened or closed

    bool isOpen = false;  // it's on the screen
    int x = 0, y = 0, width = 0, height = 0;

    // How scripts want it to look, or it is plain. The transparencies go up to 256.
    struct Style {
        int color, transparency;
        int hoverColor, hoverTransparency;
        int headerSprite, headerEdgeSprite, bottomSprite, sideSprite, bottomEdgeSprite;
        int textColor, hoverTextColor;
    };
    Style style{0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    bool isStyled = false;
    void clearSprites();  // of the style

    int defaultCursor = -1, useCursor = -1, examineCursor = -1;
    Text walkText;
    int tooltipSeed = 0;  // for the letters of the tooltip to be placed a little unevenly
    Random random;  // for the tooltips that make reading them by a program harder

    static const char* const ITEM_COLOR;

    // When what is under the mouse isn't known yet, a click has to wait for the next frame.
    enum Waiting { NOTHING, TO_OPEN, TO_CLICK };
    Waiting waiting = NOTHING;
    int waitingX = 0, waitingY = 0;

    void open();
    void close();
    void click();        // does the top one, or opens it if the user wants that
    void handleClick();  // of the mouse, in this cycle
    int firstLineY();    // from its top, of the uppermost option
    void draw();
    void drawTooltip(const Component* component, int x, int y);  // says what a click does; without a component, in a usual way
};

} // namespace rt4

#endif
