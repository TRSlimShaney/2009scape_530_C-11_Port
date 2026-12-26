#ifndef RT4_TITLESCREEN_H
#define RT4_TITLESCREEN_H

#include "core/Object.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class Sprite;

class TitleScreen {
public:
    static void open();  // the interface to log in with, instead of all others
    static void start();  // what is behind it
    static void draw();

    // Its two pictures
    enum { TOTAL = 2 };
    static void init(const Ref<Js5>& archive);     // finds them
    static int getReady(const Ref<Js5>& archive);  // how many have come; asks for the others
    static void load(const Ref<Js5>& archive);     // draws them, too
    static void clear();
    static void drawBackground();
};

} // namespace rt4

#endif
