#ifndef RT4_PREFERENCES_H
#define RT4_PREFERENCES_H

#include <cstdint>

#include "core/Object.h"
#include "core/Owned.h"

namespace rt4 {

class Client;
class Buffer;
class FileOnDisk;

// The player's settings, kept in a file.
class Preferences {
    Client& client_;


public:
    explicit Preferences(Client& client) : client_(client) {}

    // The picture
    int brightness = 3;  // 1 to 4
    bool allLevelsVisible = true;
    bool removeRoofsSelectively = true;
    bool showGroundDecorations = true;
    bool highDetailTextures = true;
    bool manyIdleAnimations = true;
    bool flickeringEffectsOn = true;
    bool manyGroundTextures = true;
    bool characterShadowsOn = true;
    int sceneryShadowsType = 2;  // 0 to 2
    bool highDetailLighting = true;
    bool highWaterDetail = true;
    bool fogEnabled = true;
    int particles = 2;  // 0 to 2
    int antiAliasingMode = 0;      // 0 to 2
    int nextAntiAliasingMode = 0;  // from the next start on

    // The window
    int windowMode = 0;  // DisplayMode::Mode
    bool sdResizable = false;  // not in the original: standard detail in a window of any size (DisplayMode::isSdResizable)
    int fullScreenWidth = 0, fullScreenHeight = 0;
    bool cursorsEnabled = true;
    bool keyboardCameraEnabled = false;

    bool stereo = true;
    int soundEffectVolume = 127;    // 0 to 127
    int musicVolume = 255;          // 0 to 255
    int ambientSoundsVolume = 127;  // 0 to 127

    int lastWorldId = 0;
    bool safeMode = false;
    bool hdr = false;
    int buildArea = 0;

    // Not in the original
    int smaa = -1;  // platform::Smaa's preset, -1 until one is chosen
    int frameLimit = 0;  // frames a second, 0 the display's rate, PortMenu::UNLIMITED
    int windowWidth = 0, windowHeight = 0;  // the window's size, 0 until one is chosen
    int textureDetail = 1;  // how many times larger, 1 for the textures as they are
    bool sdScaling = true;  // the SD picture enlarged to the window (platform/Scaling.h)
    int hudScale = 100;  // HD's interfaces, in percent (GameShell::placeCanvas)
    int tweening = 0;  // SeqType::Tweening
    bool smoothMotion = true;  // SmoothMotion
    // How far the scene is drawn. In HD far things are hidden in fog before it ends, as in the original, unless
    // distanceFog is off: then there is no fog at all.
    enum RenderDistance { DRAW_TINY, DRAW_NEAR, DRAW_REDUCED, DRAW_NORMAL };
    int renderDistance = DRAW_NORMAL;
    bool distanceFog = true;
    // HD's
    int viewTiles() const;
    int viewDistance() const { return viewTiles() * 128; }  // in fine units
    float viewFade() const { return viewTiles() / 28.0f * 256.0f; }  // how long the fog's last part is
    // SD's
    int sdViewTiles() const;
    int sdViewDistance() const { return sdViewTiles() * 140; }

    bool sentToServer = true;  // whether the server knows them as they are

    void setAllVisibleLevels(bool visible);
    int toBits();  // as the server is told

    void read();
    void write();
    // The file's contents. At least atLeast bytes (not in the original), as far as there are settings to write.
    bool decode(Buffer& buffer);  // false if there are none in it
    Buffer encode(int64_t atLeast = 0);

private:
    bool readFile(const Owned<FileOnDisk>& file);
};

} // namespace rt4

#endif
