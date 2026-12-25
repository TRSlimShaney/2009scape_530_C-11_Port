#ifndef RT4_FLAMES_H
#define RT4_FLAMES_H

#include "jvm/jvm.h"

namespace rt4 {

class JagString;
class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;

class Flames : public jvm::JObject {
public:
    static JArray<int> flameGradientSource;
    static Ref<JagString> RUNES;
    static JArray<int> flameShiftX;
    static int runesId;
    static int flameCycle;
    static JArray<int> flameBuffer1;
    static JArray<Ref<SoftwareIndexedSprite>> runes;
    static JArray<int> flameGradient;
    static JArray<int> flameBuffer2;
    static JArray<int> flameIntensityBuffer;
    static Ref<SoftwareSprite> imageFlames;
    static JArray<int> flameIntensity;
    static int flameOffset;
    static int flameSinePhase;
    static int pendingSparks;

    Flames();
    virtual ~Flames();

    static void init(Ref<Js5> archive);
    static bool isReady(Ref<Js5> archive);
    static void update();
    static void load(Ref<Js5> archive);
    static void updateFlames(int delta);
    static void setRune(Ref<SoftwareIndexedSprite> sprite);
    static void render(int x, int y);

    static void clinit();
};

} // namespace rt4

#endif
