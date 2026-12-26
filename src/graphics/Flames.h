#ifndef RT4_FLAMES_H
#define RT4_FLAMES_H

#include "core/Object.h"

namespace rt4 {

class Js5;

// The fire on both sides of the title screen, with a rune in it now and then (software renderer only)
class Flames {
public:
    static void init(Js5& archive);
    static bool isReady(Js5& archive);
    static void load(Js5& archive);
    static void update();
    static void render(int x, int y);
};

} // namespace rt4

#endif
