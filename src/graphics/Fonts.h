#ifndef RT4_FONTS_H
#define RT4_FONTS_H

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Font;
class Js5;
class SoftwareFont;

// The client's own fonts: the plain one of 11 and 12 pixels, and the bold one.
class Fonts {
public:
    static Ref<Font> p11Full;
    static Ref<Font> p12Full;
    static Ref<Font> b12Full;
    static Ref<SoftwareFont> p11FullSoftware;  // for the pictures of items

    static const int TOTAL;
    static void init(const Ref<Js5>& sprites);  // finds them
    static int getReady(const Ref<Js5>& sprites, const Ref<Js5>& metrics);  // how many files of the total have come; asks for the others
    static void load(const Ref<Js5>& sprites, const Ref<Js5>& metrics);

    // In a box in the corner. isShown: at once, instead of with the next frame.
    static void drawTextOnScreen(bool isShown, const Text& text);
};

} // namespace rt4

#endif
