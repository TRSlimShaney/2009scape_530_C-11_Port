#ifndef RT4_TITLESCREEN_H
#define RT4_TITLESCREEN_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class IndexedSprite;
class Js5;
class Sprite;

class TitleScreen {
    Client& client_;

public:
    explicit TitleScreen(Client& client);
    ~TitleScreen();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only TitleScreen.cpp knows

    void open();  // the interface to log in with, instead of all others
    static void start(Client& client);  // what is behind it
    void draw();

    // Its two pictures
    enum { TOTAL = 2 };
    void init(Js5& archive);     // finds them
    int getReady(Js5& archive);  // how many have come; asks for the others
    void load(Js5& archive);     // draws them, too
    void clear();
    void drawBackground();
};

} // namespace rt4

#endif
