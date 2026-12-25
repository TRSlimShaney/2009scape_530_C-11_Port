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
    static jvm::JArray<int> flameGradientSource;
    static jvm::Ref<JagString> RUNES;
    static jvm::JArray<int> flameShiftX;
    static int runesId;
    static int flameCycle;
    static jvm::JArray<int> flameBuffer1;
    static jvm::JArray<jvm::Ref<SoftwareIndexedSprite> > runes;
    static jvm::JArray<int> flameGradient;
    static jvm::JArray<int> flameBuffer2;
    static jvm::JArray<int> flameIntensityBuffer;
    static jvm::Ref<SoftwareSprite> imageFlames;
    static jvm::JArray<int> flameIntensity;
    static int flameOffset;
    static int flameSinePhase;
    static int pendingSparks;

    Flames();
    virtual ~Flames();

    static void init(jvm::Ref<Js5> archive);
    static bool isReady(jvm::Ref<Js5> archive);
    static void update();
    static void load(jvm::Ref<Js5> archive);
    static void updateFlames(int delta);
    static void setRune(jvm::Ref<SoftwareIndexedSprite> sprite);
    static void render(int x, int y);

    static void clinit();
};

} // namespace rt4

#endif
