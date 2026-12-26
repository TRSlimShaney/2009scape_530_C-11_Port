// The menu of what can be done with what is under the mouse. It is made anew for each frame, until it is
// opened with the right button. A click does the last option, which is shown on top.
#ifndef RT4_UI_MINIMENU_H
#define RT4_UI_MINIMENU_H

#include <cstdint>
#include <vector>

#include "core/Object.h"
#include "core/Random.h"
#include "core/Text.h"

namespace rt4 {

class Component;

class MiniMenu {
public:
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
    static std::vector<Entry> entries;
    static int size() { return (int)entries.size(); }
    static const Entry& top();  // what a click would do

    static void add(const Entry& entry);  // unless the menu is open
    static void clear();                  // but for Cancel
    static void truncate(int size);
    static void sort();
    static void removeInterfaces();       // those for components, as an interface was opened or closed

    static bool isOpen;  // it's on the screen
    static int x, y, width, height;

    // How scripts want it to look, or it is plain. The transparencies go up to 256.
    struct Style {
        int color, transparency;
        int hoverColor, hoverTransparency;
        int headerSprite, headerEdgeSprite, bottomSprite, sideSprite, bottomEdgeSprite;
        int textColor, hoverTextColor;
    };
    static Style style;
    static bool isStyled;
    static void clearSprites();  // of the style

    static int defaultCursor, useCursor, examineCursor;
    static Text walkText;
    static int tooltipSeed;  // for the letters of the tooltip to be placed a little unevenly
    static Ref<Random> random;  // for the tooltips that make reading them by a program harder

    static const char* const ITEM_COLOR;

    // When what is under the mouse isn't known yet, a click has to wait for the next frame.
    enum Waiting { NOTHING, TO_OPEN, TO_CLICK };
    static Waiting waiting;
    static int waitingX, waitingY;

    static void open();
    static void close();
    static void click();        // does the top one, or opens it if the user wants that
    static void handleClick();  // of the mouse, in this cycle
    static int firstLineY();    // from its top, of the uppermost option
    static void draw();
    static void drawTooltip(const Component* component, int x, int y);  // says what a click does; without a component, in a usual way
};

} // namespace rt4

#endif
