#ifndef RT4_FONTS_H
#define RT4_FONTS_H

#include <memory>

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Client;
class Font;
class Js5;
class SoftwareFont;

// The client's own fonts: the plain one of 11 and 12 pixels, and the bold one.
class Fonts {
    Client& client_;

public:
    explicit Fonts(Client& client);
    ~Fonts();

    struct Hidden;
    const std::unique_ptr<Hidden> hidden;  // what only Fonts.cpp knows

    Ref<Font> p11Full;
    Ref<Font> p12Full;
    Ref<Font> b12Full;
    Ref<SoftwareFont> p11FullSoftware;  // for the pictures of items

    static const int TOTAL;
    void init(Js5& sprites);  // finds them
    int getReady(Js5& sprites, Js5& metrics);  // how many files of the total have come; asks for the others
    void load(Js5& sprites, Js5& metrics);

    // In a box in the corner. isShown: at once, instead of with the next frame.
    void drawTextOnScreen(bool isShown, const Text& text);
};

} // namespace rt4

#endif
