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
    static jvm::Ref<JagString> TITLEBG;
    static jvm::Ref<JagString> LOGO;
    static bool loaded;
    static jvm::Ref<Sprite> titleBg;
    static jvm::Ref<IndexedSprite> logo;
    static int bgId;
    static int logoId;

    TitleScreen();
    virtual ~TitleScreen();

    static void load(jvm::Ref<Js5> archive);
    static void clear();
    static void init(jvm::Ref<Js5> archive);
    static int getReady(jvm::Ref<Js5> archive);
    static int getTotal();

    static void clinit();
};

} // namespace rt4

#endif
