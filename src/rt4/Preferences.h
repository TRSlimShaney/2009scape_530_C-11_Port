#ifndef RT4_PREFERENCES_H
#define RT4_PREFERENCES_H

#include "jvm/jvm.h"

namespace rt4 {

class Buffer;
class SignLink;

class Preferences : public jvm::JObject {
public:
    static int antiAliasingMode;
    static bool safeMode;
    static int brightness;
    static bool removeRoofsSelectively;
    static bool stereo;
    static bool highWaterDetail;
    static int windowMode;
    static int fullScreenHeight;
    static bool showGroundDecorations;
    static bool flickeringEffectsOn;
    static bool manyIdleAnimations;
    static int ambientSoundsVolume;
    static bool fogEnabled;
    static bool characterShadowsOn;
    static int fullScreenWidth;
    static int sceneryShadowsType;
    static bool manyGroundTextures;
    static bool highDetailLighting;
    static int musicVolume;
    static bool highDetailTextures;
    static int soundEffectVolume;
    static int lastWorldId;
    static int buildArea;
    static bool allLevelsVisible;
    static bool keyboardCameraEnabled;
    static bool cursorsEnabled;
    static bool hdr;
    static int favoriteWorlds;
    static bool sentToServer;
    static int particles;
    static int smaa;  // not in Java: platform::Smaa's preset, -1 until one is chosen

    static int frameLimit;  // not in Java: frames a second, 0 the display's rate, PortMenu::UNLIMITED
    static int windowWidth;  // not in Java: the window's size, 0 until one is chosen
    static int windowHeight;
    static int tweening;  // not in Java: SeqType::Tweening
    static int hudScale;  // not in Java: HD's interfaces, in percent (GameShell::fitCanvas)
    static bool sdScaling;  // not in Java: the SD picture enlarged to the window (platform/Scaling.h)
    static int textureDetail;  // not in Java: how many times larger, 1 for the textures as they are

    Preferences();
    virtual ~Preferences();

    static void write(jvm::Ref<SignLink> signLink);
    static void read(jvm::Ref<SignLink> signLink);
    static void setAllVisibleLevels(bool visible);
    static void setParticles(int value);
    static int getParticleSetting();
    static void decode(jvm::Ref<Buffer> buffer);
    // At least atLeast bytes (not in Java), as far as there are settings to write.
    static jvm::Ref<Buffer> encode(int64_t atLeast = 0);
    static int toInt();
};

} // namespace rt4

#endif
