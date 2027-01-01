#ifndef RT4_TITLESCREEN_H
#define RT4_TITLESCREEN_H

#include <memory>

#include "core/Object.h"

namespace rt4 {

class Client;
class IndexedSprite;
class Component;
class Font;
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
    static bool hasScene(Client& client);  // or there is the picture
    void draw();

    // Not in the original: a console first shows only the logo, and asks for the Start button. Once, when the client starts
    bool isWaiting() const { return isWaiting_; }
    void begin();
    bool hasWideForm() const;  // the graphics options, or the list of worlds: wider than a television's picture, and nothing shows behind them
    bool hides(const Component& component) const;    // a form to log in with, and so on, while it waits
    int logoDown(const Component& component) const;  // how much lower the logo is, or 0; with NativeLayout it is there already

    // Its two pictures
    enum { TOTAL = 2 };
    void init(Js5& archive);     // finds them
    int getReady(Js5& archive);  // how many have come; asks for the others
    void load(Js5& archive);     // draws them, too
    void clear();
    void drawBackground();

private:
    bool isWaiting_ = false, wasOpened_ = false;
    int framesLeft_ = 0;  // for its pictures to come
    Ref<Font> largeFont_;  // while it waits

    bool isInFirstLayer(const Component& component) const;
    bool hasPictures() const;  // of the first layer
    void askForStart();
};

} // namespace rt4

#endif
