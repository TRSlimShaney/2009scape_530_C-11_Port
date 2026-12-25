#ifndef RT4_FLAMES_H
#define RT4_FLAMES_H

#include "core/Text.h"
#include "jvm/jvm.h"

namespace rt4 {

class Js5;
class SoftwareIndexedSprite;
class SoftwareSprite;

class Flames {
public:
    static Array<int> flameGradientSource;
    static Array<int> flameShiftX;
    static int runesId;
    static int flameCycle;
    static Array<int> flameBuffer1;
    static Array<Ref<SoftwareIndexedSprite>> runes;
    static Array<int> flameGradient;
    static Array<int> flameBuffer2;
    static Array<int> flameIntensityBuffer;
    static Ref<SoftwareSprite> imageFlames;
    static Array<int> flameIntensity;
    static int flameOffset;
    static int flameSinePhase;
    static int pendingSparks;

    static void init(Ref<Js5> archive);
    static bool isReady(Ref<Js5> archive);
    static void update();
    static void load(Ref<Js5> archive);
    static void updateFlames(int delta);
    static void setRune(Ref<SoftwareIndexedSprite> sprite);
    static void render(int x, int y);
};

} // namespace rt4

#endif
