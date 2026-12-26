#ifndef RT4_PREFERENCES_H
#define RT4_PREFERENCES_H

#include <cstdint>

#include "core/Object.h"

namespace rt4 {

class Buffer;

// The player's settings, kept in a file.
class Preferences {
public:
    // The picture
    static int brightness;  // 1 to 4
    static bool allLevelsVisible;
    static bool removeRoofsSelectively;
    static bool showGroundDecorations;
    static bool highDetailTextures;
    static bool manyIdleAnimations;
    static bool flickeringEffectsOn;
    static bool manyGroundTextures;
    static bool characterShadowsOn;
    static int sceneryShadowsType;  // 0 to 2
    static bool highDetailLighting;
    static bool highWaterDetail;
    static bool fogEnabled;
    static int particles;  // 0 to 2
    static int antiAliasingMode;      // 0 to 2
    static int nextAntiAliasingMode;  // from the next start on

    // The window
    static int windowMode;  // DisplayMode::Mode
    static int fullScreenWidth, fullScreenHeight;
    static bool cursorsEnabled;
    static bool keyboardCameraEnabled;

    static bool stereo;
    static int soundEffectVolume;    // 0 to 127
    static int musicVolume;          // 0 to 255
    static int ambientSoundsVolume;  // 0 to 127

    static int lastWorldId;
    static bool safeMode;
    static bool hdr;
    static int buildArea;

    // Not in the original
    static int smaa;  // platform::Smaa's preset, -1 until one is chosen
    static int frameLimit;  // frames a second, 0 the display's rate, PortMenu::UNLIMITED
    static int windowWidth, windowHeight;  // the window's size, 0 until one is chosen
    static int textureDetail;  // how many times larger, 1 for the textures as they are
    static bool sdScaling;  // the SD picture enlarged to the window (platform/Scaling.h)
    static int hudScale;  // HD's interfaces, in percent (GameShell::placeCanvas)
    static int tweening;  // SeqType::Tweening
    static bool smoothMotion;  // SmoothMotion

    static bool sentToServer;  // whether the server knows them as they are

    static void setAllVisibleLevels(bool visible);
    static int toBits();  // as the server is told

    static void read();
    static void write();
    // The file's contents. At least atLeast bytes (not in the original), as far as there are settings to write.
    static void decode(Buffer& buffer);
    static Ref<Buffer> encode(int64_t atLeast = 0);
};

} // namespace rt4

#endif
