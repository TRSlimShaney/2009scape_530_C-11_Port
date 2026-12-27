#ifndef RT4_UI_MOUSECURSOR_H
#define RT4_UI_MOUSECURSOR_H

namespace rt4 {

class Client;

// How the mouse's arrow looks. -1: as usual
class MouseCursor {
    Client& client_;


public:
    explicit MouseCursor(Client& client) : client_(client) {}

    int ofScripts = -1;  // that they want, unless what is under the mouse has its own
    int shown = -1;
    void show(int id);
};

} // namespace rt4

#endif
