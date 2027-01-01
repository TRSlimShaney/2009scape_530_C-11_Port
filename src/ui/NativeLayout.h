// Not in the original: the large view's interfaces at the pixels of a PlayStation 2's television, 512 by 448. The game's own
// layout is for 765 by 503 at least. Here the tabs are a single row at the bottom, the chat is lower and a little narrower, and
// the tabs' panel lies over the chat. A window is as wide as the picture: while there is one, the
// minimap and the chat make room, and the panel waits at the right until the pointer or a controller goes there. What matters is kept away from the edges at the sides, which a television doesn't show.
#ifndef RT4_UI_NATIVELAYOUT_H
#define RT4_UI_NATIVELAYOUT_H

namespace rt4 {

class Client;
class Component;

class NativeLayout {
public:
    enum { EDGE = 16 };

    // After InterfaceLayout has done so by the game's own rules
    static void setSize(Component& component);
    static void setPlace(Component& component, int parentHeight);
    static void update(Client& client);  // once a cycle: what changes with the windows and the chat's questions
    static bool slideIn(Client& client);  // the panel, if it waits beside a window or a question
    static bool isOfChat(int interface);
};

} // namespace rt4

#endif
