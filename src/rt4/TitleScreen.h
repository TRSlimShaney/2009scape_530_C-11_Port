#ifndef RT4_TITLESCREEN_H
#define RT4_TITLESCREEN_H

#include "jvm/jvm.h"

namespace rt4 {

class IndexedSprite;
class JagString;
class Js5;
class Sprite;

class TitleScreen : public jvm::JObject {
public:
    static Ref<JagString> TITLEBG;
    static Ref<JagString> LOGO;
    static bool loaded;
    static Ref<Sprite> titleBg;
    static Ref<IndexedSprite> logo;
    static int bgId;
    static int logoId;

    TitleScreen();
    virtual ~TitleScreen();

    static void load(Ref<Js5> archive);
    static void clear();
    static void init(Ref<Js5> archive);
    static int getReady(Ref<Js5> archive);
    static int getTotal();

    static void clinit();
};

} // namespace rt4

#endif
