// Lists what can be done with what is under the mouse, in the menu.
#ifndef RT4_UI_MENUENTRIES_H
#define RT4_UI_MENUENTRIES_H

namespace rt4 {

class Client;
class Component;

class MenuEntries {
public:
    static void addComponent(Client& client, const Component& component, int mouseX, int mouseY);  // the mouse from its corner
    static void addScene(Client& client, int x, int y, int width, int height, int mouseX, int mouseY);  // the view of the game: x to height
};

} // namespace rt4

#endif
