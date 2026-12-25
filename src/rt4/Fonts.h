#ifndef RT4_FONTS_H
#define RT4_FONTS_H

#include "jvm/jvm.h"

namespace rt4 {

class Font;
class JagString;
class Js5;
class SoftwareFont;

class Fonts : public jvm::JObject {
public:
    static Ref<Font> p11Full;
    static Ref<Font> p12Full;
    static Ref<Font> b12Full;
    static Ref<SoftwareFont> p11FullSoftware;

    Fonts();
    virtual ~Fonts();

    static int getReady(Ref<Js5> fontArchive, Ref<Js5> metricsArchive);
    static int getTotal();
    static void load(Ref<Js5> fontArchive, Ref<Js5> metricsArchive);
    static void drawTextOnScreen(bool swapBuffers, Ref<JagString> text);
};

} // namespace rt4

#endif
