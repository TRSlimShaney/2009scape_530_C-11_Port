#ifndef RT4_FONTS_H
#define RT4_FONTS_H

#include "core/Object.h"
#include "core/Text.h"

namespace rt4 {

class Font;
class Js5;
class SoftwareFont;

class Fonts {
public:
    static Ref<Font> p11Full;
    static Ref<Font> p12Full;
    static Ref<Font> b12Full;
    static Ref<SoftwareFont> p11FullSoftware;

    static int getReady(Ref<Js5> fontArchive, Ref<Js5> metricsArchive);
    static int getTotal();
    static void load(Ref<Js5> fontArchive, Ref<Js5> metricsArchive);
    static void drawTextOnScreen(bool swapBuffers, Text text);
};

} // namespace rt4

#endif
