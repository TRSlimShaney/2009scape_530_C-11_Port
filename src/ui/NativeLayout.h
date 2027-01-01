// Not in the original: the large view's interfaces at the pixels of a PlayStation 2's television, 512 by 448. The game's own
// layout is for 765 by 503 at least. Here the tabs are a single row at the bottom, the chat is lower and a little narrower, and
// the tabs' panel lies over the chat. A window is as wide as the picture: while there is one, the
// minimap and the chat make room, and the panel waits at the right until the pointer or a controller goes there. What matters is kept away from the edges, which a television doesn't show.
#ifndef RT4_UI_NATIVELAYOUT_H
#define RT4_UI_NATIVELAYOUT_H

namespace rt4 {

class Client;
class Component;

class NativeLayout {
public:
    // EDGE: what a television may not show at each of the four sides. SCENE_EDGE: most televisions show a part of that, so the
    // scene and what is behind the tabs only end this far from the sides. COVERED: the lines at the bottom, from the end of the chat box,
    // where no scene is drawn: the tabs and the chat buttons are there.
    enum { EDGE = 16, SCENE_EDGE = 8, COVERED = 64 + EDGE, SCENE_HEIGHT = 448 - COVERED };

    // After InterfaceLayout has done so by the game's own rules
    static void setSize(Component& component);
    static void setPlace(Component& component, int parentHeight);
    static void update(Client& client);  // once a cycle: what changes with the windows and the chat's questions
    static bool slideIn(Client& client);  // the panel, if it waits beside a window or a question
    static void drawBackground(Client& client, int x, int y, int width);  // of the tabs and the chat buttons, where the scene ends
    static bool hasMap();
    static int rightOfHints();   // up to where there is room at the top, beside the minimap or what is there without it
    static int bottomOfPoints();  // and where there is room below the points
    static bool isOfChat(int interface);
    static bool isChatLine(const Component& component);  // the game never breaks one: what is too long gets a smaller font
    static bool hasLargeLogo;  // on the title, while it waits for the Start button
};

} // namespace rt4

#endif
