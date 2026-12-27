// What is drawn over people's heads: what they say, their icons, health and hits, and arrows.
#ifndef RT4_UI_OVERHEADS_H
#define RT4_UI_OVERHEADS_H

namespace rt4 {

class Client;

class Overheads {
public:
    static void draw(Client& client);    // on GameView
    static void update(Client& client);  // every cycle; what they say goes away
};

} // namespace rt4

#endif
