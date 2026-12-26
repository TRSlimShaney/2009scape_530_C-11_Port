#ifndef RT4_UI_MOUSECURSOR_H
#define RT4_UI_MOUSECURSOR_H

namespace rt4 {

// How the mouse's arrow looks. -1: as usual
class MouseCursor {
public:
    static int ofScripts;  // that they want, unless what is under the mouse has its own
    static int shown;
    static void show(int id);
};

} // namespace rt4

#endif
