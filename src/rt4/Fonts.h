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
    static jvm::Ref<Font> p11Full;
    static jvm::Ref<Font> p12Full;
    static jvm::Ref<Font> b12Full;
    static jvm::Ref<SoftwareFont> p11FullSoftware;

    Fonts();
    virtual ~Fonts();

    static int getReady(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive);
    static int getTotal();
    static void load(jvm::Ref<Js5> fontArchive, jvm::Ref<Js5> metricsArchive);
    static void drawTextOnScreen(bool swapBuffers, jvm::Ref<JagString> text);
};

} // namespace rt4

#endif
