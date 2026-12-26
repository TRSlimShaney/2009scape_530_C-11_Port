#ifndef RT4_TITLESCREEN_H
#define RT4_TITLESCREEN_H

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class IndexedSprite;
class Js5;
class Sprite;

class TitleScreen {
public:
    static bool loaded;
    static Ref<Sprite> titleBg;
    static Ref<IndexedSprite> logo;
    static int bgId;
    static int logoId;

    static void open();  // the interface to log in with, instead of all others
    static void start();  // what is behind it
    static void draw();

    static void load(Ref<Js5> archive);
    static void clear();
    static void init(Ref<Js5> archive);
    static int getReady(Ref<Js5> archive);
    static int getTotal();
};

} // namespace rt4

#endif
